/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_gtm_axim.h"                /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "bsp_api.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/
#define GTM_AXIM_OPEN     (0x4158494DU)
#define GTM_AXIM_CLOSE    (0x00000000U)

/**********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

/** GTM_AXIM implementation of interface. */
const gtm_axim_api_t g_gtm_axim_on_gtm_axim = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open         = R_GTM_AXIM_Open,          /* PRQA S 3635 ++ # Advisory R-17.12 */
    .close        = R_GTM_AXIM_Close,
    .slotAllocate = R_GTM_AXIM_SlotAllocate,
    .slotRelease  = R_GTM_AXIM_SlotRelease,
    .read         = R_GTM_AXIM_Read,
    .write        = R_GTM_AXIM_Write,
    .statusGet    = R_GTM_AXIM_StatusGet /* PRQA S 3635 -- */
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup GTM_AXIM
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Public functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes the GTM AXIM module. Implements @ref gtm_axim_api_t::open.
 *
 * @retval FSP_SUCCESS                 Initialization successful.
 * @retval FSP_ERR_ASSERTION           p_api_ctrl or p_cfg is NULL.
 * @retval FSP_ERR_ALREADY_OPEN        Module is already open.
 * @retval FSP_ERR_HW_LOCKED           No free slots available.
 **********************************************************************************************************************/
fsp_err_t R_GTM_AXIM_Open (gtm_axim_ctrl_t * const p_ctrl, gtm_axim_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    gtm_axim_instance_ctrl_t * p_instance_ctrl = (gtm_axim_instance_ctrl_t *) p_ctrl;          /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_AXIM_CFG_PARAM_CHECKING_ENABLE

    /* Validate input parameters and check if the module is already open */
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    FSP_ERROR_RETURN(GTM_AXIM_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif

    /* Store user configuration and set the base register address */
    p_instance_ctrl->p_cfg      = p_cfg;
    p_instance_ctrl->p_axim_reg = R_GTM0_AXIM; /* PRQA S 0306 # Advisory R-11.4 */

    /* Get AXIM cluster instance index */
    uint8_t instance = p_instance_ctrl->p_cfg->instance;

    /* Map the pointer to the specific cluster registers for fast access */
    p_instance_ctrl->p_axim_cls = &p_instance_ctrl->p_axim_reg->CLS[instance];

    volatile R_GTM0_AXIM_CLS_Type * p_axim_cls = p_instance_ctrl->p_axim_cls;            /* PRQA S 3678 # Advisory R-8.13 */

    /* Ensure at least one slot is free and the bus is responsive */
    uint16_t free_slots = (uint16_t) (p_axim_cls->AXIM_FREE & GTM_AXIM_VALID_SLOT_MASK); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    if (GTM_AXIM_ZERO == free_slots)
    {
        /* All slots are busy or hardware is unresponsive */
        return FSP_ERR_HW_LOCKED;
    }

    /* Mark the control block as successfully opened */
    p_instance_ctrl->open = GTM_AXIM_OPEN;

    /* All done. */
    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Closes the GTM AXIM module and releases all occupied slots. Implements @ref gtm_axim_api_t::close.
 *
 * @retval FSP_SUCCESS                 Close successful.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN            Module is not currently open.
 **********************************************************************************************************************/
fsp_err_t R_GTM_AXIM_Close (gtm_axim_ctrl_t * const p_ctrl)                           /* PRQA S 1505 # Advisory R-8.7 */
{
    gtm_axim_instance_ctrl_t * p_instance_ctrl = (gtm_axim_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

#if GTM_AXIM_CFG_PARAM_CHECKING_ENABLE

    /* Validate input parameter and ensure the module is currently open */
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ERROR_RETURN(GTM_AXIM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Get the pointer to the cluster registers */
    volatile R_GTM0_AXIM_CLS_Type * p_axim_cls = p_instance_ctrl->p_axim_cls;

    /* Read the current free slots from hardware */
    uint16_t free_slots = (uint16_t) (p_axim_cls->AXIM_FREE & GTM_AXIM_VALID_SLOT_MASK); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Calculate which slots are currently allocated or busy */
    uint16_t busy_slots = (uint16_t) (~(uint32_t) free_slots & GTM_AXIM_VALID_SLOT_MASK);

    /* Forcefully release all active slots to ensure a clean hardware state */
    if (busy_slots != GTM_AXIM_ZERO)
    {
        p_axim_cls->AXIM_RELEASE = busy_slots; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* Mark the control block as closed */
    p_instance_ctrl->open = GTM_AXIM_CLOSE;

    /* All done. */
    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Allocates a free AXIM slot dynamically.
 *
 * @param[in]   p_ctrl      Pointer to the control block.
 * @param[out]  p_slot_id   Pointer to a variable where the allocated Slot ID will be stored.
 *
 * @retval FSP_SUCCESS                 Slot successfully allocated.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_slot_id is NULL.
 * @retval FSP_ERR_NOT_OPEN            Module is not currently open.
 * @retval FSP_ERR_OUT_OF_MEMORY       No free slots are currently available.
 **********************************************************************************************************************/
fsp_err_t R_GTM_AXIM_SlotAllocate (gtm_axim_ctrl_t * const p_ctrl, uint8_t * const p_slot_id) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    gtm_axim_instance_ctrl_t * p_instance_ctrl = (gtm_axim_instance_ctrl_t *) p_ctrl;         /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_AXIM_CFG_PARAM_CHECKING_ENABLE

    /* Validate input parameters and verify the module is open */
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_slot_id);
    FSP_ERROR_RETURN(GTM_AXIM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Get the pointer to the cluster registers */
    volatile R_GTM0_AXIM_CLS_Type * p_axim_cls = p_instance_ctrl->p_axim_cls; /* PRQA S 3678 # Advisory R-8.13 */

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Check if there are any free slots available before triggering allocation */
    uint16_t free_slots = (uint16_t) (p_axim_cls->AXIM_FREE & GTM_AXIM_VALID_SLOT_MASK); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    if (GTM_AXIM_ZERO == free_slots)
    {
        /* Hardware has no available slots */
        return FSP_ERR_OUT_OF_MEMORY;
    }

    /* Read the REQUEST register to trigger hardware-assisted allocation and extract the ID */
    uint8_t allocated_slot = (uint8_t) p_axim_cls->AXIM_REQUEST_b.REQID; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Check if allcation slot failed */
    FSP_ERROR_RETURN(allocated_slot < GTM_AXIM_MAX_SLOTS, FSP_ERR_OUT_OF_MEMORY);

    /* Return the successfully allocated Slot ID to the user */
    *p_slot_id = allocated_slot;

    FSP_CRITICAL_SECTION_EXIT;

    /* All done. */
    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Releases a previously allocated AXIM slot back to the hardware.
 *
 * @param[in]   p_ctrl      Pointer to the control block.
 * @param[in]   slot_id     The ID of the slot to be released.
 *
 * @retval FSP_SUCCESS                 Slot successfully released.
 * @retval FSP_ERR_ASSERTION           p_ctrl is NULL, or slot_id is out of bounds.
 * @retval FSP_ERR_NOT_OPEN            Module is not currently open.
 * @retval FSP_ERR_INVALID_ARGUMENT    Slot is already free.
 **********************************************************************************************************************/
fsp_err_t R_GTM_AXIM_SlotRelease (gtm_axim_ctrl_t * const p_ctrl, uint8_t const slot_id) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    gtm_axim_instance_ctrl_t * p_instance_ctrl = (gtm_axim_instance_ctrl_t *) p_ctrl;    /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_AXIM_CFG_PARAM_CHECKING_ENABLE

    /* Validate control pointer, module open state, and slot ID boundary */
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(slot_id < GTM_AXIM_MAX_SLOTS);
    FSP_ERROR_RETURN(GTM_AXIM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Get the pointer to the cluster registers */
    volatile R_GTM0_AXIM_CLS_Type * p_axim_cls = p_instance_ctrl->p_axim_cls;

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Verify that the slot is currently allocated (not already free) before releasing */
    uint16_t free_slots = (uint16_t) (p_axim_cls->AXIM_FREE & GTM_AXIM_VALID_SLOT_MASK); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    if ((free_slots & (uint16_t) (1U << slot_id)) != 0U)                                 /* PRQA S 4391 # DP_MSR_R-10.8_UC1 */
    {
        /* Slot is already free (double-free attempt), return error to prevent hardware misuse */
        return FSP_ERR_INVALID_ARGUMENT;
    }

    /* Write '1' to free the slot */
    p_axim_cls->AXIM_RELEASE = (uint32_t) (GTM_AXIM_ONE << slot_id); /* PRQA S 0662, 4391 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1, DP_MSR_R-10.8_UC1 */

    FSP_CRITICAL_SECTION_EXIT;

    /* All done. */
    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Initiates an AXI Read transaction to fetch data from system memory into GTM.
 * @note This is a non-blocking function. Call R_GTM_AXIM_StatusGet() to wait for data.
 *
 * @param[in]   p_ctrl            Pointer to the control block.
 * @param[in]   slot_id           The ID of the allocated slot.
 * @param[in]   axi_source_addr   The 32-bit source address on the U2x system bus.
 * @param[in]   p_info            Pointer to transaction configuration.
 *
 * @retval FSP_SUCCESS                 Transaction successfully queued.
 * @retval FSP_ERR_ASSERTION           Null pointers or invalid arguments.
 * @retval FSP_ERR_NOT_OPEN            Module is not open.
 * @retval FSP_ERR_INVALID_ARGUMENT    Slot is currently free (unallocated).
 * @retval FSP_ERR_IN_USE              Slot is currently busy.
 **********************************************************************************************************************/
fsp_err_t R_GTM_AXIM_Read (gtm_axim_ctrl_t * const                   p_ctrl, /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
                           uint8_t const                             slot_id,
                           uint32_t const                            axi_source_addr,
                           gtm_axim_transaction_info_t const * const p_info)
{
    gtm_axim_instance_ctrl_t * p_instance_ctrl = (gtm_axim_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_AXIM_CFG_PARAM_CHECKING_ENABLE

    /* Validate control pointers, module state, and slot ID boundary */
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_info);
    FSP_ASSERT(slot_id < GTM_AXIM_MAX_SLOTS);
    FSP_ERROR_RETURN(GTM_AXIM_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Verify that the slot is actually allocated before modifying its registers */
    uint16_t free_slots = (uint16_t) (p_instance_ctrl->p_axim_cls->AXIM_FREE & GTM_AXIM_VALID_SLOT_MASK); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    if ((free_slots & (uint16_t) (1U << slot_id)) != 0U)                                                  /* PRQA S 4391 # DP_MSR_R-10.8_UC1 */
    {
        /* Slot is currently free (unallocated), writing to it is illegal */
        return FSP_ERR_INVALID_ARGUMENT;
    }

    /* Get the pointer to the specific slot registers */
    volatile R_GTM0_AXIM_CLS_SLOT_Type * p_axim_slot = &p_instance_ctrl->p_axim_cls->SLOT[slot_id];

    /* Get status of slot id */
    uint32_t status = p_axim_slot->AXIM_SLOT_STATUS; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reject if the slot is currently busy */
    uint32_t busy_mask = GTM_AXIM_SLOT_STATUS_QUEUED_Msk | GTM_AXIM_SLOT_STATUS_STARTED_Msk;
    if ((status & busy_mask) != 0U)                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* Prevent overwriting the active transaction's configuration */
        return FSP_ERR_IN_USE;
    }

    uint32_t cfg1_val = 0U;

    /* Set transaction indication to Read */
    cfg1_val |= (GTM_AXIM_INDICATION_READ << GTM_AXIM_AXI_RW_POS);       /* PRQA S 1841, 4523, 4542 # DP_MSR_R-10.4_UC1, DP_MSR_R-10.1_UC1, DP_MSR_R-10.1_UC1 */

    /* Set data payload size (1, 2, or 4 bytes) */
    cfg1_val |= ((uint32_t) p_info->data_size << GTM_AXIM_AXI_SIZE_POS); /* PRQA S 1821, 4523, 4532 # DP_MSR_R-10.4_UC1, DP_MSR_R-10.1_UC1, DP_MSR_R-10.1_UC1 */

    /* Set arbitration priority for the bus */
    cfg1_val |= ((uint32_t) p_info->slot_priority << GTM_AXIM_PRIO_POS); /* PRQA S 1821, 4523, 4532 # DP_MSR_R-10.4_UC1, DP_MSR_R-10.1_UC1, DP_MSR_R-10.1_UC1 */

    /* Set AXI priority mode */
    cfg1_val |= (3U << GTM_AXIM_AXI_PROT_POS);                           /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */

    /* Configure address auto-increment parameters if enabled */
    if (p_info->auto_increment == GTM_AXIM_AUTO_INCREMENT_ENABLE)
    {
        cfg1_val |= (GTM_AXIM_AUTO_INCREMENT_ENABLE << GTM_AXIM_AUTO_INCR_POS); /* PRQA S 1841, 4523, 4542 # DP_MSR_R-10.4_UC1, DP_MSR_R-10.1_UC1, DP_MSR_R-10.1_UC1 */

        cfg1_val |= ((uint32_t) p_info->increment_step << GTM_AXIM_INCR_POS);
    }

    /* Write CFG1 configuration to hardware */
    p_axim_slot->AXIM_SLOT_CFG1 = cfg1_val; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    uint32_t cfg2_val = 0U;

    /* Assign a unique AXI ID based on the slot index */
    cfg2_val |= ((uint32_t) slot_id << GTM_AXIM_AXI_ID_POS);

    /* Write CFG2 configuration to hardware */
    p_axim_slot->AXIM_SLOT_CFG2 = cfg2_val;            /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* TRIGGER: Write the source address to initiate the AXI Read transaction */
    p_axim_slot->AXIM_SLOT_ADDR_LOW = axi_source_addr; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;

    /* All done. */
    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Initiates an AXI Write transaction to send data from GTM to system memory or peripherals.
 * * @note This is a non-blocking function. For non-posted writes, call R_GTM_AXIM_StatusGet()
 * to verify when the transaction is completely finished and acknowledged by the slave.
 *
 * @param[in]   p_ctrl            Pointer to the AXIM control block.
 * @param[in]   slot_id           The ID of the allocated slot (e.g., 0 to 3).
 * @param[in]   axi_dest_addr     The 32-bit destination address on the U2x system bus.
 * @param[in]   data              The up to 32-bit data payload to be written.
 * @param[in]   p_info            Pointer to transaction configuration (size, priority, write type, etc.).
 *
 * @retval FSP_SUCCESS                 Transaction successfully triggered.
 * @retval FSP_ERR_ASSERTION           Null pointers provided or arguments out of bounds.
 * @retval FSP_ERR_NOT_OPEN            Module is not currently open.
 * @retval FSP_ERR_INVALID_ARGUMENT    Slot is currently free (unallocated).
 * @retval FSP_ERR_IN_USE              Slot is currently busy.
 **********************************************************************************************************************/
fsp_err_t R_GTM_AXIM_Write (gtm_axim_ctrl_t * const                   p_ctrl, /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
                            uint8_t const                             slot_id,
                            uint32_t const                            axi_dest_addr,
                            uint32_t const                            data,
                            gtm_axim_transaction_info_t const * const p_info)
{
    gtm_axim_instance_ctrl_t * p_instance_ctrl = (gtm_axim_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_AXIM_CFG_PARAM_CHECKING_ENABLE

    /* Validate control pointers, module state, and ensure slot ID is within bounds */
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_info);
    FSP_ASSERT(slot_id < GTM_AXIM_MAX_SLOTS);
    FSP_ERROR_RETURN(GTM_AXIM_OPEN == p_instance_ctrl->open,FSP_ERR_NOT_OPEN);
#endif

    FSP_CRITICAL_SECTION_DEFINE;
    FSP_CRITICAL_SECTION_ENTER;

    /* Verify that the slot is actually allocated before modifying its registers */
    uint16_t free_slots = (uint16_t) (p_instance_ctrl->p_axim_cls->AXIM_FREE & GTM_AXIM_VALID_SLOT_MASK); /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    if ((free_slots & (uint16_t) (1U << slot_id)) != 0U)                                                  /* PRQA S 4391 # DP_MSR_R-10.8_UC1 */
    {
        /* Slot is currently free (unallocated), writing to it is illegal */
        return FSP_ERR_INVALID_ARGUMENT;
    }

    /* Get extended configuration structures */
    gtm_axim_extended_cfg_t * p_axim_ext = (gtm_axim_extended_cfg_t *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316, 3678, 0311 # Advisory R-11.5, Advisory R-8.13, DP_MSR_R-11.8_UC1 */

    volatile R_GTM0_AXIM_CLS_SLOT_Type * p_axim_slot = &p_instance_ctrl->p_axim_cls->SLOT[slot_id];

    /* Get status of slot id */
    uint32_t status = p_axim_slot->AXIM_SLOT_STATUS; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* Reject if the slot is currently busy */
    uint32_t busy_mask = GTM_AXIM_SLOT_STATUS_QUEUED_Msk | GTM_AXIM_SLOT_STATUS_STARTED_Msk;
    if ((status & busy_mask) != 0U)                  /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    {
        /* Prevent overwriting the active transaction's configuration */
        return FSP_ERR_IN_USE;
    }

    uint32_t cfg1_val = 0U;

    /* Set transaction indication to Write */
    cfg1_val |= (GTM_AXIM_INDICATION_WRITE << GTM_AXIM_AXI_RW_POS);      /* PRQA S 1841, 4523, 4542 # DP_MSR_R-10.4_UC1, DP_MSR_R-10.1_UC1, DP_MSR_R-10.1_UC1 */

    /* Set data payload size (1, 2, or 4 bytes) */
    cfg1_val |= ((uint32_t) p_info->data_size << GTM_AXIM_AXI_SIZE_POS); /* PRQA S 1821, 4523, 4532 # DP_MSR_R-10.4_UC1, DP_MSR_R-10.1_UC1, DP_MSR_R-10.1_UC1 */

    /* Set arbitration priority for the bus */
    cfg1_val |= ((uint32_t) p_info->slot_priority << GTM_AXIM_PRIO_POS); /* PRQA S 1821, 4523, 4532 # DP_MSR_R-10.4_UC1, DP_MSR_R-10.1_UC1, DP_MSR_R-10.1_UC1 */

    /* Set AXI priority mode */
    cfg1_val |= (3U << GTM_AXIM_AXI_PROT_POS);                           /* PRQA S 0499 # DP_MSR_R-12.2_UC1 */

    /* Configure address auto-increment parameters if enabled */
    if (p_info->auto_increment == GTM_AXIM_AUTO_INCREMENT_ENABLE)
    {
        cfg1_val |= (GTM_AXIM_AUTO_INCREMENT_ENABLE << GTM_AXIM_AUTO_INCR_POS); /* PRQA S 1841, 4523, 4542 # DP_MSR_R-10.4_UC1, DP_MSR_R-10.1_UC1, DP_MSR_R-10.1_UC1 */

        cfg1_val |= ((uint32_t) p_info->increment_step << GTM_AXIM_INCR_POS);
    }

    /* Write CFG1 configuration to hardware */
    p_axim_slot->AXIM_SLOT_CFG1 = cfg1_val; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    uint32_t cfg2_val = 0U;

    /* Assign a unique AXI ID based on the slot index */
    cfg2_val |= ((uint32_t) slot_id << GTM_AXIM_AXI_ID_POS);

    /* Set the write type (posted or non-posted) */
    cfg2_val |= ((uint32_t) p_axim_ext->write_type << GTM_AXIM_AXI_ID_POSTED_WRITE_POS);

    /* Write CFG2 configuration to hardware */
    p_axim_slot->AXIM_SLOT_CFG2 = cfg2_val;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* CRITICAL ORDER: Data MUST be written into the register before triggering the transaction */
    p_axim_slot->AXIM_SLOT_DATA_LOW = data;          /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    /* TRIGGER: Write the destination address to initiate the AXI Write transaction */
    p_axim_slot->AXIM_SLOT_ADDR_LOW = axi_dest_addr; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */

    FSP_CRITICAL_SECTION_EXIT;

    /* All done. */
    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Gets the current status of a specific AXIM slot.
 *
 * @param[in]   p_ctrl      Pointer to the control block.
 * @param[in]   slot_id     The ID of the slot to check.
 * @param[out]  p_status    Pointer to the status structure to be filled.
 *
 * @retval FSP_SUCCESS                 Status successfully retrieved.
 * @retval FSP_ERR_ASSERTION           p_ctrl or p_status is NULL, or slot_id is invalid.
 * @retval FSP_ERR_NOT_OPEN            Module is not currently open.
 **********************************************************************************************************************/
fsp_err_t R_GTM_AXIM_StatusGet (gtm_axim_ctrl_t * const p_ctrl,uint8_t const slot_id,gtm_axim_status_t * const p_status) /* PRQA S 1505, 3673 # Advisory R-8.7, Advisory R-8.13 */
{
    gtm_axim_instance_ctrl_t * p_instance_ctrl = (gtm_axim_instance_ctrl_t *) p_ctrl;                                    /* PRQA S 0316, 3678 # Advisory R-11.5, Advisory R-8.13 */

#if GTM_AXIM_CFG_PARAM_CHECKING_ENABLE

    /* Validate control pointers, module state, and ensure slot ID is within bounds */
    FSP_ASSERT(NULL != p_instance_ctrl);
    FSP_ASSERT(NULL != p_status);
    FSP_ASSERT(slot_id < GTM_AXIM_MAX_SLOTS);
    FSP_ERROR_RETURN(GTM_AXIM_OPEN == p_instance_ctrl->open,FSP_ERR_NOT_OPEN);
#endif

    /* Get the pointer to the specific slot registers */
    volatile R_GTM0_AXIM_CLS_SLOT_Type * p_axim_slot = &p_instance_ctrl->p_axim_cls->SLOT[slot_id];     /* PRQA S 3678 # Advisory R-8.13 */

    /* Get the State of Slot */
    p_status->alloc    = (gtm_axim_slot_occupation_indication_t) p_axim_slot->AXIM_SLOT_STATUS_b.ALLOC; /* PRQA S 4342, 0662 ++ # Advisory R-10.5, DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    p_status->queued   = (gtm_axim_arbitration_t) p_axim_slot->AXIM_SLOT_STATUS_b.QUEUED;
    p_status->started  = (gtm_axim_started_t) p_axim_slot->AXIM_SLOT_STATUS_b.STARTED;
    p_status->ready    = (gtm_axim_ready_t) p_axim_slot->AXIM_SLOT_STATUS_b.READY;
    p_status->response = (gtm_axim_response_t) p_axim_slot->AXIM_SLOT_STATUS_b.RESP;                    /* PRQA S 4342, 0662 -- */

    /* Clear read data */
    p_status->read_data = 0U;

    /* If the transaction is READY, safely fetch the payload from the DATA_LOW register */
    if (GTM_AXIM_READY_FINISHED == p_status->ready)
    {
        /* In READY state, AXIM_SLOT_DATA_LOW holds the result of a Read operation */
        p_status->read_data = p_axim_slot->AXIM_SLOT_DATA_LOW; /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
    }

    /* All done. */
    return FSP_SUCCESS;
}

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @} (end addtogroup GTM_AXIM)
 **********************************************************************************************************************/
