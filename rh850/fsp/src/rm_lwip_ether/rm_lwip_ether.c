/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes   <System Includes> , "Project Includes"
 ***********************************************************************************************************************/
#include "rm_lwip_ether.h"             /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */

#include "netif/etharp.h"
#include "lwip/sys.h"
#include "lwip/timeouts.h"
#include "lwip/priv/memp_priv.h"

/***********************************************************************************************************************
 * Macro definitions
 ***********************************************************************************************************************/
#define LWIP_ETHER_MINIMUM_FRAME_SIZE      (60U)    /* Minimum number of transmitted data */
#define LWIP_ETHER_LINKUP_CHECK_TIMEOUT    (32768U) /* Minimum number of wait for PHY Link Up */

/***********************************************************************************************************************
 * Typedef definitions
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * Exported global variables (to be accessed by other files)
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * Exported global function
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * Private global variables and functions
 ***********************************************************************************************************************/

/* Static functions */
static err_t         rm_lwip_ether_output(struct netif * p_netif, struct pbuf * p_pbuf);
static void          rm_lwip_ether_buffer_init(rm_lwip_ether_instance_t * p_lwip_instance);
static void          rm_lwip_ether_check_link_status(void * p_lwip_instance);
static void          rm_lwip_ether_free_pbuf_zero_copy(struct pbuf * p_pbuf);
static void          rm_lwip_ether_free_pbuf(struct pbuf * p_pbuf);
static void          rm_lwip_ether_remove(struct netif * p_netif);
static inline void   rx_free_list_init(rx_free_list_t * p_rx_free_list, void ** pp_slot_storage, uint16_t slot_count);
static inline void   rx_free_list_push(rx_free_list_t * p_rx_free_list, void * p_buffer_to_push);
static inline void * rx_free_list_pop(rx_free_list_t * p_rx_free_list);
static void          rm_lwip_ether_hw_input(rm_lwip_ether_instance_t * p_lwip_instance);

#if !NO_SYS
static void rm_lwip_ether_input_thread(void * arg);

#endif

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup RM_LWIP_ETHER
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initialize ethernet hardware and lwIP network interface.
 * This function is passed to netif_add()
 * @param[in] p_netif                               Pointer lwIP network interface block.
 * @retval  ERR_IF                                  Low-level netif error.
 * @retval  ERR_OK                                  Channel opened successfully.
 **********************************************************************************************************************/
err_t rm_lwip_ether_init (struct netif * p_netif) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    fsp_err_t fsp_err;
    err_t     lwip_err;

    rm_lwip_ether_instance_t * p_lwip_instance;
    ether_instance_t         * p_ether_instance;                                                                /* PRQA S 3678 # Advisory R-8.13 */

    FSP_ERROR_RETURN(NULL != p_netif, ERR_IF);                                                                  /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
    FSP_ERROR_RETURN(NULL != p_netif->state, ERR_IF);                                                           /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
    FSP_ERROR_RETURN(NULL != ((rm_lwip_ether_instance_t *) (p_netif->state))->p_cfg->p_ether_instance, ERR_IF); /* PRQA S 0316,4423 # Advisory R-11.5, DP_MSR_R-10.3_UC1 */

    p_lwip_instance  = (rm_lwip_ether_instance_t *) (p_netif->state);                                           /* PRQA S 0316 # Advisory R-11.5 */
    p_ether_instance = p_lwip_instance->p_cfg->p_ether_instance;

    /* Set netif to lwIP port instance */
    p_lwip_instance->p_ctrl->p_netif = p_netif;

    /* Set flags indicating the capability of the interface. */
    p_netif->flags = p_lwip_instance->p_cfg->flags;

    /* Set maximum transfer unit. */
    p_netif->mtu = p_lwip_instance->p_cfg->mtu;

    /* Set MAC hardware address */
    (void) memcpy(&p_netif->hwaddr[0], &p_ether_instance->p_cfg->p_mac_address[0], sizeof(p_netif->hwaddr));

    /* Set hardware address length of Ethernet. */
    p_netif->hwaddr_len = ETH_HWADDR_LEN;

    /* Set output function that support ARP. */
    p_netif->output = etharp_output;            /* PRQA S 3635 # Advisory R-17.12 */

    /* Set function to send a Ethernet frame */
    p_netif->linkoutput = rm_lwip_ether_output; /* PRQA S 3635 # Advisory R-17.12 */

    /* Set interface name: netif->name holds 2 characters without terminating null character */
    p_netif->name[0] = p_lwip_instance->p_cfg->interface_name[0];
    p_netif->name[1] = p_lwip_instance->p_cfg->interface_name[1];

    /* Set end process */
    netif_set_remove_callback(p_netif, rm_lwip_ether_remove); /* PRQA S 3635 # Advisory R-17.12 */

    /* Initialize Ethernet module */
    fsp_err = p_ether_instance->p_api->open(p_ether_instance->p_ctrl, p_ether_instance->p_cfg);

    /* Initialize variables for zerocopy TX. */
    if (ETHER_ZEROCOPY_ENABLE == p_ether_instance->p_cfg->zerocopy)
    {
        p_lwip_instance->p_ctrl->p_tx_buffer_head = NULL;
        p_lwip_instance->p_ctrl->p_tx_buffer_tail = NULL;
    }

    if (FSP_SUCCESS == fsp_err)
    {
        lwip_err = ERR_OK;             /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */

        /* Check link status periodically.*/
        rm_lwip_ether_check_link_status(p_lwip_instance);
        rm_lwip_ether_buffer_init(p_lwip_instance);

#if !NO_SYS
        if (0 == p_lwip_instance->p_ctrl->input_thread_exist)
        {
            /* Create the mbox here (before the RX ISR can fire and before the input thread is
             * started) so rm_lwip_ether_input() never races the input thread's own setup. */
            p_lwip_instance->p_ctrl->p_read_complete_mbox = (sys_mbox_t *) mem_malloc(sizeof(sys_mbox_t));
            sys_mbox_new(p_lwip_instance->p_ctrl->p_read_complete_mbox, 1);

/* GCC compilier occur aggregate-return warning on FreeRTOS port. */
 #if defined(__GNUC__)
  #pragma GCC diagnostic push
  #pragma GCC diagnostic ignored "-Waggregate-return"
 #endif

            /* Start input thread. */
            sys_thread_new("lwip_ether_input_thread",
                           rm_lwip_ether_input_thread,
                           p_lwip_instance,
                           p_lwip_instance->p_cfg->input_thread_stacksize,
                           p_lwip_instance->p_cfg->input_thread_priority);
 #if defined(__GNUC__)
  #pragma GCC diagnostic pop
 #endif

            p_lwip_instance->p_ctrl->input_thread_exist = true;
        }
#endif
    }
    else
    {
        lwip_err = ERR_IF;             /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
    }

    return lwip_err;
}

/*******************************************************************************************************************//**
 * Function Name: rm_lwip_ether_output
 * Send frame of pbuf.
 * @param[in] p_netif                               Pointer lwIP network interface block.
 * @param[in] p_pbuf                                Pointer to the transmit buffer.
 * @retval  ERR_IF                                  Low-level netif error.
 * @retval  ERR_OK                                  Send frame successfully.
 **********************************************************************************************************************/
static err_t rm_lwip_ether_output (struct netif * p_netif, struct pbuf * p_pbuf)               /* PRQA S 3673 # Advisory R-8.13 */
{
    fsp_err_t fsp_err;
    rm_lwip_ether_instance_t * p_lwip_instance  = (rm_lwip_ether_instance_t *) p_netif->state; /* PRQA S 0316,3678 # Advisory R-11.5, Advisory R-8.13 */
    ether_instance_t         * p_ether_instance = p_lwip_instance->p_cfg->p_ether_instance;    /* PRQA S 3678 # Advisory R-8.13 */
    err_t         lwip_err         = ERR_OK;                                                   /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */
    struct pbuf * temp             = p_pbuf;
    uint8_t     * p_current_buffer = NULL;
    bool          has_leading_pad  = false;
    struct pbuf * p_send_pbuf      = NULL;
    uint16_t      skip_bytes       = 0U;

    /* Exclude lwIP's ETH_PAD_SIZE head-pbuf padding so the minimum-frame check isn't fooled by
     * pad-inclusive tot_len. */
    uint16_t real_len = (uint16_t) (temp->tot_len - ETH_PAD_SIZE); /* PRQA S 1860,4393 # DP_MSR_R-10.4_UC1, DP_MSR_R-10.8_UC1 */
    uint16_t len      = real_len;

    /* If it is shorter than 60 bytes, change the frame size to 60 bytes. */
    if (len < LWIP_ETHER_MINIMUM_FRAME_SIZE)
    {
        len = LWIP_ETHER_MINIMUM_FRAME_SIZE;
    }

    if ((NULL == temp->next) && (LWIP_ETHER_MINIMUM_FRAME_SIZE <= real_len))
    {
        p_send_pbuf = temp;

        /* Prevent releasing this buffer before transmission completes. */
        pbuf_ref(p_send_pbuf);

        has_leading_pad = true;
    }
    else
    {
        p_send_pbuf = pbuf_alloc(PBUF_RAW, len, PBUF_RAM);
        if (NULL != p_send_pbuf)
        {
            /* Zero the whole buffer first so that any Ethernet minimum-frame padding tacked on
             * below real_len bytes of content is well-defined instead of leaking stale mempool
             * data onto the wire. */
            (void) memset(p_send_pbuf->payload, 0, len);

            p_current_buffer = p_send_pbuf->payload; /* PRQA S 0317 # Advisory R-11.5 */

            /* Merge send buffers into one, stripping the leading pad from the head pbuf only;
             * subsequent pbufs in the chain (payload data) carry no such reservation. */
            skip_bytes = ETH_PAD_SIZE;

            while (NULL != temp)
            {
                (void) memcpy(p_current_buffer, (char *) temp->payload + skip_bytes, temp->len - skip_bytes); /* PRQA S 0316,0488,1495,4491 # Advisory R-11.5, Advisory R-18.4, DP_MSR_R-21.15_UC1, DP_MSR_R-10.6_UC1 */
                p_current_buffer += (temp->len - skip_bytes);                                                 /* PRQA S 0488 # Advisory R-18.4 */
                temp              = temp->next;
                skip_bytes        = 0U;
            }
        }
    }

    if (NULL != p_send_pbuf)
    {
        uint8_t * p_payload = (uint8_t *) p_send_pbuf->payload; /* PRQA S 0316 # Advisory R-11.5 */
        uint32_t  tx_len    = len;

        if (has_leading_pad)
        {
            /* p_send_pbuf is the original pbuf chain head: its payload still has the
             * leading pad, which the merge-copy path above already strips for its own buffer.
             * "len" is already pad-excluded (computed from real_len), so only the read pointer
             * needs to skip the pad here -- tx_len must NOT be reduced again. */
            p_payload += ETH_PAD_SIZE; /* PRQA S 0488 # Advisory R-18.4 */
        }

        fsp_err = p_ether_instance->p_api->write(p_ether_instance->p_ctrl, p_payload, tx_len);
    }
    else
    {
        fsp_err = FSP_ERR_INVALID_POINTER;
    }

    /* If the write operation fails, the buffer is not output. */
    if (fsp_err != FSP_SUCCESS)
    {
        lwip_err = ERR_IF;             /* PRQA S 4423 # DP_MSR_R-10.3_UC1 */

        /* Free the buffer. */
        if (NULL != p_send_pbuf)
        {
            p_send_pbuf->p_next_tx_pbuf = NULL;
            (void) pbuf_free(p_send_pbuf);
        }
    }
    else
    {
        /* Free the buffer when non-zerocopy mode. */
        if (ETHER_ZEROCOPY_DISABLE == p_ether_instance->p_cfg->zerocopy)
        {
            p_send_pbuf->p_next_tx_pbuf = NULL;
            (void) pbuf_free(p_send_pbuf);
        }
        else
        {
            p_send_pbuf->p_next_tx_pbuf = NULL;

            /* Store the buffer when zerocopy mode. */
            if (NULL == p_lwip_instance->p_ctrl->p_tx_buffer_tail)
            {
                p_lwip_instance->p_ctrl->p_tx_buffer_tail = p_send_pbuf;
                p_lwip_instance->p_ctrl->p_tx_buffer_head = p_send_pbuf;
            }
            else
            {
                p_lwip_instance->p_ctrl->p_tx_buffer_tail->p_next_tx_pbuf = p_send_pbuf;
                p_lwip_instance->p_ctrl->p_tx_buffer_tail                 = p_send_pbuf;
            }
        }
    }

    return lwip_err;
}

/*******************************************************************************************************************//**
 * Function Name: rm_lwip_ether_input
 * Process receive frame in LwIP
 * @param[in] p_lwip_instance                                Pointer to lwip instance control block
 **********************************************************************************************************************/
void rm_lwip_ether_input (rm_lwip_ether_instance_t * p_lwip_instance) /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
#if !NO_SYS

    /* Send a message to input thread. */
    sys_mbox_trypost_fromisr(p_lwip_instance->p_ctrl->p_read_complete_mbox,
                             &p_lwip_instance->p_ctrl->read_complete_message);
#else
    rm_lwip_ether_hw_input(p_lwip_instance);
#endif
}

/*******************************************************************************************************************//**
 * Function Name: rm_lwip_ether_hw_input
 * Receive frame and notify it to lwIP.
 * @param[in] p_lwip_instance                                Pointer to lwip instance control block
 **********************************************************************************************************************/
static void rm_lwip_ether_hw_input (rm_lwip_ether_instance_t * p_lwip_instance)
{
    ether_instance_t  * p_ether_instance      = p_lwip_instance->p_cfg->p_ether_instance; /* PRQA S 3678 # Advisory R-8.13 */
    struct netif      * p_target_netif        = p_lwip_instance->p_ctrl->p_netif;
    fsp_err_t           read_status           = FSP_SUCCESS;
    uint32_t            rx_frame_length_bytes = 0U;
    void              * p_rx_buffer           = NULL;
    void              * p_new_rx_dma_buffer   = NULL;
    rm_lwip_rx_pbuf_t * p_custom_pbuf         = NULL;
    struct pbuf       * p_pbuf;
    void              * p_padding_buffer = NULL;
    while (FSP_SUCCESS == read_status) /* PRQA S 0771 # Advisory R-15.4 */
    {
        if (ETHER_ZEROCOPY_ENABLE == p_ether_instance->p_cfg->zerocopy)
        {
            /* Zero-copy: allocate custom pbuf header; payload will point to current RX DMA buffer */
            rm_lwip_rx_pbuf_t * p_rx_custom_pbuf =
                (rm_lwip_rx_pbuf_t *) memp_malloc_pool(p_lwip_instance->p_cfg->p_rx_pbuf_mempool); /* PRQA S 0316,0317 # Advisory R-11.5 */
            if (!p_rx_custom_pbuf)
            {
                break;
            }

            p_rx_custom_pbuf->p_lwip_instance           = p_lwip_instance;
            p_rx_custom_pbuf->pbuf.custom_free_function = rm_lwip_ether_free_pbuf_zero_copy; /* PRQA S 3635 # Advisory R-17.12 */

            p_pbuf = pbuf_alloced_custom(PBUF_RAW,
                                         0,
                                         PBUF_REF,
                                         &p_rx_custom_pbuf->pbuf,
                                         NULL,
                                         (uint16_t) p_ether_instance->p_cfg->ether_buffer_size);

            /* p_rx_buffer/p_pbuf->payload is really allocated from, for every ether type. */
            rx_frame_length_bytes =
                ((const struct memp_desc *) p_lwip_instance->p_cfg->p_rx_buffers_mempool)->size; /* PRQA S 0316 # Advisory R-11.5 */
            read_status = p_ether_instance->p_api->read(p_ether_instance->p_ctrl,
                                                        &p_pbuf->payload,
                                                        &rx_frame_length_bytes);

            /* Hand over current RX DMA buffer to lwIP until pbuf_free() invokes custom_free_function */
            p_rx_custom_pbuf->p_buffer = p_pbuf->payload;

            if (read_status != FSP_SUCCESS)
            {
                (void) pbuf_free(p_pbuf);
                break;
            }

            /* Provide a new RX buffer to the descriptor and advance the ring */
            p_new_rx_dma_buffer = rx_free_list_pop(&p_lwip_instance->p_ctrl->rx_free_list);
            if (!p_new_rx_dma_buffer)
            {
                (void) pbuf_free(p_pbuf);
                break;
            }

            p_ether_instance->p_api->rxBufferUpdate(p_ether_instance->p_ctrl, p_new_rx_dma_buffer);

            /* Populate pbuf length and deliver to lwIP */
            p_pbuf->len     = (uint16_t) rx_frame_length_bytes;
            p_pbuf->tot_len = (uint16_t) rx_frame_length_bytes;

            if (p_target_netif->input(p_pbuf, p_target_netif) != ERR_OK) /* PRQA S 1881 # DP_MSR_R-10.4_UC1 */
            {
                (void) pbuf_free(p_pbuf);
            }

            p_ether_instance->p_api->bufferRelease(p_ether_instance->p_ctrl);
        }
        else
        {
            /* Allocate a custom pbuf. */
            p_custom_pbuf = (rm_lwip_rx_pbuf_t *) memp_malloc_pool(p_lwip_instance->p_cfg->p_rx_pbuf_mempool); /* PRQA S 0316,0317 # Advisory R-11.5 */
            if (NULL == p_custom_pbuf)
            {
                break;
            }

            /* Allocate a buffer that store received frame. */
            p_rx_buffer = memp_malloc_pool(p_lwip_instance->p_cfg->p_rx_buffers_mempool);                /* PRQA S 0317 # Advisory R-11.5 */
            if (NULL == p_rx_buffer)
            {
                memp_free_pool(p_custom_pbuf->p_lwip_instance->p_cfg->p_rx_pbuf_mempool, p_custom_pbuf); /* PRQA S 0317 # Advisory R-11.5 */
                break;
            }

            /* Set custom pbuf members. */
            p_custom_pbuf->p_lwip_instance           = p_lwip_instance;
            p_custom_pbuf->pbuf.custom_free_function = rm_lwip_ether_free_pbuf; /* PRQA S 3635 # Advisory R-17.12 */

            p_pbuf = pbuf_alloced_custom(PBUF_RAW,
                                         0,
                                         PBUF_REF,
                                         &p_custom_pbuf->pbuf,
                                         NULL,
                                         (uint16_t) p_ether_instance->p_cfg->ether_buffer_size + ETH_PAD_SIZE);       /* PRQA S 1860,4434 # DP_MSR_R-10.4_UC1, DP_MSR_R-10.3_UC1 */

            p_padding_buffer = (uint8_t *) p_rx_buffer + ETH_PAD_SIZE;                                                /* PRQA S 0316,0488 # Advisory R-11.5, Advisory R-18.4 */

            /* p_rx_buffer/p_pbuf->payload is really allocated from, for every ether type. */
            rx_frame_length_bytes =                                                                                   /* PRQA S 4434 # DP_MSR_R-10.3_UC1 */
                                    ((const struct memp_desc *) p_lwip_instance->p_cfg->p_rx_buffers_mempool)->size - /* PRQA S 0316,1860 # Advisory R-11.5, DP_MSR_R-10.4_UC1 */
                                    ETH_PAD_SIZE;
            read_status = p_ether_instance->p_api->read(p_ether_instance->p_ctrl,
                                                        p_padding_buffer,
                                                        &rx_frame_length_bytes);
            p_pbuf->payload         = p_rx_buffer;
            p_custom_pbuf->p_buffer = p_pbuf->payload;
            if (read_status != FSP_SUCCESS)
            {
                (void) pbuf_free(p_pbuf);
                break;
            }

            /* Set packet length */
            p_pbuf->len     = (uint16_t) rx_frame_length_bytes + ETH_PAD_SIZE;                               /* PRQA S 1860,4434 # DP_MSR_R-10.4_UC1, DP_MSR_R-10.3_UC1 */
            p_pbuf->tot_len = (uint16_t) rx_frame_length_bytes + ETH_PAD_SIZE;                               /* PRQA S 1860,4434 # DP_MSR_R-10.4_UC1, DP_MSR_R-10.3_UC1 */

            /* Notify packet */
            if (p_lwip_instance->p_ctrl->p_netif->input(p_pbuf, p_lwip_instance->p_ctrl->p_netif) != ERR_OK) /* PRQA S 1881 # DP_MSR_R-10.4_UC1 */
            {
                (void) pbuf_free(p_pbuf);
            }
        }
    }
}

/*******************************************************************************************************************//**
 * Function Name: rm_lwip_ether_free_tx_buffer
 * Release transmitted TX pbufs (zero-copy) based on the hardware completion pointer.
 * Frees pbufs from the head of the driver-maintained TX list until the payload matches
 * the buffer returned by txStatusGet(), then updates head/tail accordingly.
 * @param[in]  p_lwip_instance    Pointer to lwIP instance control block
 **********************************************************************************************************************/
void rm_lwip_ether_free_tx_buffer (rm_lwip_ether_instance_t * p_lwip_instance)      /* PRQA S 3673,1503 # Advisory R-8.13, DP_MSR_R-2.1_UC1 */
{
    ether_instance_t * p_ether_instance = p_lwip_instance->p_cfg->p_ether_instance; /* PRQA S 3678 # Advisory R-8.13 */
    void             * p_last_buffer    = NULL;                                     /* PRQA S 3678 # Advisory R-8.13 */
    void             * p_current_buffer = NULL;                                     /* PRQA S 3678 # Advisory R-8.13 */
    fsp_err_t          err;
    struct pbuf      * p_current_pbuf = p_lwip_instance->p_ctrl->p_tx_buffer_head;
    struct pbuf      * p_next_pbuf;

    err = p_ether_instance->p_api->txStatusGet(p_ether_instance->p_ctrl, &p_last_buffer);
    if (FSP_SUCCESS == err)
    {
        do
        {
            if (NULL == p_current_pbuf)
            {
                break;
            }

            /* Get the buffer to be released next. */
            p_current_buffer = p_current_pbuf->payload;

            /* Get the next pbuf of the chain. */
            p_next_pbuf = p_current_pbuf->p_next_tx_pbuf;

            /* Release the buffer. */
            (void) pbuf_free(p_current_pbuf);

            p_current_pbuf = p_next_pbuf;

            /* Continue the release process until the last transmitted buffer is reached. */
        } while (p_current_buffer != p_last_buffer);

        /* Update pbuf list. */
        p_lwip_instance->p_ctrl->p_tx_buffer_head = p_current_pbuf;

        /* When all TX buffers are released, also initialize tail to NULL. */
        if (NULL == p_lwip_instance->p_ctrl->p_tx_buffer_head)
        {
            p_lwip_instance->p_ctrl->p_tx_buffer_tail = NULL;
        }
    }
}

/** @} (end addtogroup RM_LWIP_ETHER) */

/*******************************************************************************************************************//**
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Function Name: rm_lwip_ether_free_pbuf
 * Free buffer for RX in non-zero copy mode.
 * @param[in] p_pbuf                                Pointer to the Rx buffer.
 **********************************************************************************************************************/
static void rm_lwip_ether_free_pbuf (struct pbuf * p_pbuf)
{
    rm_lwip_rx_pbuf_t * p_custom_pbuf = (rm_lwip_rx_pbuf_t *) p_pbuf; /* PRQA S 0310 # DP_MSR_R-11.3_UC1 */

    /* Release RX buffer and custom pbuf. */
    if (NULL != p_custom_pbuf->p_buffer)
    {
        memp_free_pool(p_custom_pbuf->p_lwip_instance->p_cfg->p_rx_buffers_mempool, p_custom_pbuf->p_buffer); /* PRQA S 0317 # Advisory R-11.5 */
    }

    memp_free_pool(p_custom_pbuf->p_lwip_instance->p_cfg->p_rx_pbuf_mempool, p_custom_pbuf);                  /* PRQA S 0317 # Advisory R-11.5 */
}

/*******************************************************************************************************************//**
 * Function Name: rm_lwip_ether_free_pbuf_zero_copy
 * Free buffer for RX in Zero copy mode.
 * @param[in] p_pbuf                                Pointer to the Rx buffer.
 **********************************************************************************************************************/
static void rm_lwip_ether_free_pbuf_zero_copy (struct pbuf * p_pbuf)
{
    rm_lwip_rx_pbuf_t * p_custom_pbuf = (rm_lwip_rx_pbuf_t *) p_pbuf; /* PRQA S 0310 # DP_MSR_R-11.3_UC1 */

    if (p_custom_pbuf->p_buffer)
    {
        rx_free_list_push(&p_custom_pbuf->p_lwip_instance->p_ctrl->rx_free_list, p_custom_pbuf->p_buffer);
        p_custom_pbuf->p_buffer = NULL;
    }

    memp_free_pool(p_custom_pbuf->p_lwip_instance->p_cfg->p_rx_pbuf_mempool, p_custom_pbuf);   /* PRQA S 0317 # Advisory R-11.5 */
}

/*******************************************************************************************************************//**
 * Function Name: rm_lwip_ether_remove
 * Terminating network driver.
 * @param[in] p_netif                               Pointer lwIP network interface block.
 **********************************************************************************************************************/
static void rm_lwip_ether_remove (struct netif * p_netif)                                      /* PRQA S 3673 # Advisory R-8.13 */
{
    rm_lwip_ether_instance_t * p_lwip_instance  = (rm_lwip_ether_instance_t *) p_netif->state; /* PRQA S 0316 # Advisory R-11.5 */
    ether_instance_t         * p_ether_instance = p_lwip_instance->p_cfg->p_ether_instance;    /* PRQA S 3678 # Advisory R-8.13 */
    struct pbuf              * p_next_pbuf;

    /* Remove lwip timer for link check. */
    sys_untimeout(rm_lwip_ether_check_link_status, p_lwip_instance);                           /* PRQA S 3635 # Advisory R-17.12 */

    /* Remove the pointer to netif. */
    p_lwip_instance->p_ctrl->p_netif = NULL;

    /* Close Ethernet driver. */
    p_ether_instance->p_api->close(p_ether_instance->p_ctrl);

    /* Free stored tx buffers. */
    if (ETHER_ZEROCOPY_ENABLE == p_ether_instance->p_cfg->zerocopy)
    {
        while (NULL != p_lwip_instance->p_ctrl->p_tx_buffer_head)
        {
            p_next_pbuf = p_lwip_instance->p_ctrl->p_tx_buffer_head->p_next_tx_pbuf;
            (void) pbuf_free(p_lwip_instance->p_ctrl->p_tx_buffer_head);
            p_lwip_instance->p_ctrl->p_tx_buffer_head = p_next_pbuf;
        }

        p_lwip_instance->p_ctrl->p_tx_buffer_tail = NULL;
    }
}

/*******************************************************************************************************************//**
 * Function Name: rm_lwip_ether_check_link_status
 * Checking link status periodically.
 * @param[in] p_lwip_instance                                Pointer to lwip instance control block
 **********************************************************************************************************************/
static void rm_lwip_ether_check_link_status (void * p_lwip_instance)
{
    ether_instance_t * p_ether_instance = ((rm_lwip_ether_instance_t *) p_lwip_instance)->p_cfg->p_ether_instance; /* PRQA S 0316,3678 # Advisory R-11.5, Advisory R-8.13 */
    fsp_err_t          err              = FSP_SUCCESS;
    uint32_t           time_out         = 0U;

    do
    {
        /* When the Ethernet link status read from the PHY-LSI Basic Status register is link-up,
         * Initializes the module and make auto negotiation. */
        err = p_ether_instance->p_api->linkProcess(p_ether_instance->p_ctrl);
        time_out++;
    } while ((FSP_SUCCESS != err) && (time_out <= LWIP_ETHER_LINKUP_CHECK_TIMEOUT));

    /* Check link status periodically */
    sys_timeout(((rm_lwip_ether_instance_t *) p_lwip_instance)->p_cfg->link_check_interval, /* PRQA S 0316 # Advisory R-11.5 */
                rm_lwip_ether_check_link_status,                                            /* PRQA S 3635 # Advisory R-17.12 */
                p_lwip_instance);
}

/*******************************************************************************************************************//**
 * Function Name: rm_lwip_ether_buffer_init
 * Initialize RX buffers.
 * @param[in] p_lwip_instance                                Pointer to lwip instance control block
 **********************************************************************************************************************/
static void rm_lwip_ether_buffer_init (rm_lwip_ether_instance_t * p_lwip_instance) /* PRQA S 3673 # Advisory R-8.13 */
{
    ether_instance_t * p_ether_instance;                                           /* PRQA S 3678 # Advisory R-8.13 */
    void             * p_rx_buffer;
    void            ** pp_rx_buffer_slots;                                         /* Storage for free-list slots (array of pointers) */
    uint32_t           loop_index;
    uint16_t           rx_buffer_pool_count;

    /* Initialize local variables */
    rx_buffer_pool_count = p_lwip_instance->p_cfg->rx_buffer_pool_size;
    p_ether_instance     = p_lwip_instance->p_cfg->p_ether_instance;
    pp_rx_buffer_slots   = NULL;

    /* Initialize lwIP private memory pools used by the driver */
    memp_init_pool(p_lwip_instance->p_cfg->p_rx_pbuf_mempool);                            /* PRQA S 0317 # Advisory R-11.5 */
    memp_init_pool(p_lwip_instance->p_cfg->p_rx_buffers_mempool);                         /* PRQA S 0317 # Advisory R-11.5 */

    if (ETHER_ZEROCOPY_ENABLE == p_ether_instance->p_cfg->zerocopy)
    {
        pp_rx_buffer_slots = (void **) mem_malloc(rx_buffer_pool_count * sizeof(void *)); /* PRQA S 0316,4461 # Advisory R-11.5, DP_MSR_R-10.3_UC1 */
        if (pp_rx_buffer_slots == NULL)
        {

            /* Allocation failed: nothing to initialize; driver should handle this in remove/cleanup path */
            return;
        }

        /* Initialize free-list with allocated slot storage */
        rx_free_list_init(&p_lwip_instance->p_ctrl->rx_free_list,
                          pp_rx_buffer_slots,
                          p_lwip_instance->p_cfg->rx_buffer_pool_size);

        /* Pre-allocate all RX DMA buffers into the free-list */
        for (loop_index = 0; loop_index < rx_buffer_pool_count; loop_index++)
        {
            p_rx_buffer = memp_malloc_pool(p_lwip_instance->p_cfg->p_rx_buffers_mempool); /* PRQA S 0317 # Advisory R-11.5 */
            rx_free_list_push(&p_lwip_instance->p_ctrl->rx_free_list, p_rx_buffer);
        }

        /* Prime each RX descriptor with a buffer from the free-list and advance the ring */
        for (loop_index = 0; loop_index < p_ether_instance->p_cfg->num_rx_descriptors; loop_index++)
        {
            p_rx_buffer = rx_free_list_pop(&p_lwip_instance->p_ctrl->rx_free_list);

            /* Assign buffer to the current descriptor */
            p_ether_instance->p_api->rxBufferUpdate(p_ether_instance->p_ctrl, p_rx_buffer);
        }
    }
}

/*******************************************************************************************************************//**
 * Function Name: rx_free_list_init
 * Initialize the ring free-list storage.
 * @param[in]  p_rx_free_list       Pointer to free-list control block
 * @param[in]  pp_slot_storage      Pointer to array of slots (void*), used as storage for the free-list
 * @param[in]  slot_count           Number of slots in the storage array
 **********************************************************************************************************************/
static inline void rx_free_list_init (rx_free_list_t * p_rx_free_list, void ** pp_slot_storage, uint16_t slot_count)
{
    /* Initialize ring indices and counters */
    p_rx_free_list->bufs  = pp_slot_storage;
    p_rx_free_list->size  = slot_count;
    p_rx_free_list->head  = 0U;
    p_rx_free_list->tail  = 0U;
    p_rx_free_list->count = 0U;
}

/*******************************************************************************************************************//**
 * Function Name: rx_free_list_push
 * Push one buffer pointer into the free-list (ring).
 * @param[in,out] p_rx_free_list    Pointer to free-list control block
 * @param[in]     p_buffer_to_push  Pointer to buffer to be inserted into the free-list
 **********************************************************************************************************************/
static inline void rx_free_list_push (rx_free_list_t * p_rx_free_list, void * p_buffer_to_push)
{
    /* Declare protection token at function start (FSP style) */
    SYS_ARCH_DECL_PROTECT(protection_level);

    /* Enter critical section: head/tail/count are shared between contexts */
    SYS_ARCH_PROTECT(protection_level);

    if (p_rx_free_list->count < p_rx_free_list->size)
    {
        /* Insert at head and advance the head index modulo size */
        p_rx_free_list->bufs[p_rx_free_list->head] = p_buffer_to_push;
        p_rx_free_list->head =
            (uint16_t) ((p_rx_free_list->head + 1U) % p_rx_free_list->size);
        p_rx_free_list->count++;       /* PRQA S 3387 # Advisory R-13.3 */
    }

    /* else: overflow; silently drop or add diagnostics if needed */

    /* Exit critical section */
    SYS_ARCH_UNPROTECT(protection_level);
}

/*******************************************************************************************************************//**
 * Function Name: rx_free_list_pop
 * Pop one buffer pointer from the free-list (ring).
 * @param[in,out] p_rx_free_list    Pointer to free-list control block
 * @retval        void*             Pointer to popped buffer; NULL if the free-list is empty
 **********************************************************************************************************************/
static inline void * rx_free_list_pop (rx_free_list_t * p_rx_free_list)
{
    /* Local variables declared at the top of the function */
    void * p_popped_buffer = NULL;

    /* Declare protection token at function start (FSP style) */
    SYS_ARCH_DECL_PROTECT(protection_level);

    /* Enter critical section: head/tail/count are shared between contexts */
    SYS_ARCH_PROTECT(protection_level);

    if (p_rx_free_list->count > 0U)
    {
        /* Read from tail and advance the tail index modulo size */
        p_popped_buffer      = p_rx_free_list->bufs[p_rx_free_list->tail];
        p_rx_free_list->tail =
            (uint16_t) ((p_rx_free_list->tail + 1U) % p_rx_free_list->size);
        p_rx_free_list->count--;       /* PRQA S 3387 # Advisory R-13.3 */
    }

    /* else: underflow; return NULL */

    /* Exit critical section */
    SYS_ARCH_UNPROTECT(protection_level);

    return p_popped_buffer;
}

/**
 * Thread for receiving process.
 */
#if !NO_SYS
static void rm_lwip_ether_input_thread (void * arg)
{
    rm_lwip_ether_instance_t * p_lwip_instance = (rm_lwip_ether_instance_t *) arg;
    uint32_t                 * p_read_complete_flag;

    /* p_read_complete_mbox is created by rm_lwip_ether_init() before this thread is started,
     * so it is guaranteed to be ready before any RX ISR can post to it. */
    while (true)
    {
        sys_mbox_fetch(p_lwip_instance->p_ctrl->p_read_complete_mbox, (void **) &p_read_complete_flag);
        rm_lwip_ether_hw_input(p_lwip_instance);
    }
}

#endif
