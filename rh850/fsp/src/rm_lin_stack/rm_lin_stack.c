/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "rm_lin_stack.h"              /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "rm_lin_stack_cfg.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "LSTK" in ASCII, used to determine if LIN Stack is open */
#define LIN_STACK_OPEN                                (0x4C53544BU)
#define LIN_STACK_PRV_ID_MSK                          (0x3FU)

/* Transport layer*/
#define RM_LIN_STACK_SEQ_NUMBER_MAX                   (0xFU)
#define RM_LIN_STACK_NAD_MASK                         (0xFFU)
#define RM_LIN_STACK_NAD_BROADCAST                    (0x7FU)
#define RM_LIN_STACK_NAD_FUNCTION                     (0x7EU)
#define RM_LIN_STACK_MASTER_REQ_DIAG                  (0x3CU)
#define RM_LIN_STACK_SLAVE_RES_DIAG                   (0x7DU)
#define RM_LIN_STACK_ID_RESERVED1                     (0xFEU)
#define RM_LIN_STACK_ID_RESERVED2                     (0xBFU)
#define RM_LIN_STACK_SUPP_ID                          (0xFFU)
#define RM_LIN_STACK_FUNC_ID                          (0xFFU)
#define RM_LIN_STACK_MAX_PID_ASSIGN                   (4U)
#define RM_LIN_STACK_SLAVE_SCHEDULE                   (0U)
#define RM_LIN_STACK_MAX_ID                           (0x3FU)
#define RM_LIN_STACK_PID_FRAME_IGNORE                 (0xFFU)
#define RM_LIN_STACK_PID_SLEEP_FRAME                  (0x3CU)
#define RM_LIN_STACK_PID_INVALID_FRAME                (0xFFU)
#define RM_LIN_STACK_DEV_POSITIVE_RESPONSE            (0x40U)
#define RM_LIN_STACK_SUPPLIER_IDENTIFIER_WILDCARDS    (0x7FFFU)
#define RM_LIN_STACK_FUNCTION_IDENTIFIER_WILDCARDS    (0xFFFFU)
#define RM_LIN_STACK_SINGLE_FRAME_IDX                 (1U)
#define RM_LIN_STACK_FIRST_FRAME_IDX                  (0U)
#define RM_LIN_STACK_PID_FRAME_UNASSIGN               (0U)
#define RM_LIN_STACK_INVALID_LENGTH_SDU               (0U)
#define RM_LIN_STACK_NUMBER_FRAME_SCHEDULE_NULL       (0U)
#define RM_LIN_STACK_N_CR_AS_TIMER_MAX                (1000U)

#define RM_LIN_STACK_OFFSET_PCI                       (1U)
#define RM_LIN_STACK_OFFSET_SF_DATA                   (2U)
#define RM_LIN_STACK_OFFSET_CF_DATA                   (2U)
#define RM_LIN_STACK_OFFSET_FF_DL_LSB                 (2U)
#define RM_LIN_STACK_OFFSET_FF_DATA                   (3U)

#define RM_LIN_STACK_MASK_DL                          (0xFU)
#define RM_LIN_STACK_FF_DL1                           (0xFU)
#define RM_LIN_STACK_FF_DL2                           (0xFFU)
#define RM_LIN_STACK_PADDING_BYTE                     (0xFFU)

#define RM_LIN_STACK_FRAME_STANDARD_SIZE              (8U)
#define RM_LIN_STACK_DL_SF_MAX                        (6U)
#define RM_LIN_STACK_DL_FF_MAX                        (5U)
#define RM_LIN_STACK_DL_CF_MAX                        (6U)

#define RM_LIN_STACK_MRF_ID                           (0x3CU)
#define RM_LIN_STACK_SRF_ID                           (0x3DU)

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void rm_lin_stack_call_callback(lin_stack_instance_ctrl_t const * p_ctrl,
                                       lin_stack_callback_args_t       * p_args);
__STATIC_INLINE void rm_lin_stack_handle_rx_header(lin_stack_instance_ctrl_t       * p_ctrl,
                                                   lin_stack_callback_args_t const * p_args);
__STATIC_INLINE void rm_lin_stack_handle_tx_frame(lin_stack_instance_ctrl_t * const p_ctrl,
                                                  lin_stack_callback_args_t       * p_args);
__STATIC_INLINE void rm_lin_stack_handle_rx_frame(lin_stack_instance_ctrl_t * const p_ctrl,
                                                  lin_stack_callback_args_t       * p_args);

static fsp_err_t rm_lin_stack_frame_transmit(lin_stack_instance_ctrl_t        * p_ctrl,
                                             lin_stack_schedule_table_t const * p_schedule,
                                             uint8_t                            frame_slot_idx);
static fsp_err_t rm_lin_stack_frame_receive(lin_stack_instance_ctrl_t        * p_ctrl,
                                            lin_stack_schedule_table_t const * p_schedule,
                                            uint8_t                            frame_slot_idx);

__STATIC_INLINE uint16_t rm_lin_stack_calculate_num_msg_pdu(uint16_t dl_sdu);

__STATIC_INLINE fsp_err_t rm_lin_stack_tp_tx(lin_stack_instance_ctrl_t    * p_ctrl,
                                             lin_stack_frame_info_t const * p_frame_info);
__STATIC_INLINE fsp_err_t rm_lin_stack_tp_tx_sf(lin_stack_instance_ctrl_t    * p_ctrl,
                                                lin_stack_frame_info_t const * p_frame_info);
__STATIC_INLINE fsp_err_t rm_lin_stack_tp_tx_ff(lin_stack_instance_ctrl_t    * p_ctrl,
                                                lin_stack_frame_info_t const * p_frame_info);
__STATIC_INLINE fsp_err_t rm_lin_stack_tp_tx_cf(lin_stack_instance_ctrl_t    * p_ctrl,
                                                lin_stack_frame_info_t const * p_frame_info);
__STATIC_INLINE fsp_err_t rm_lin_stack_tp_rx(lin_stack_instance_ctrl_t    * p_ctrl,
                                             lin_stack_frame_info_t const * p_frame_info);
__STATIC_INLINE fsp_err_t rm_lin_stack_tp_rx_cf(lin_stack_instance_ctrl_t const * p_ctrl,
                                                lin_stack_frame_info_t const    * p_frame_info);

static void rm_lin_stack_ldsendmessage(lin_stack_instance_ctrl_t * const p_ctrl,
                                       uint16_t                          length,
                                       uint8_t                           nad,
                                       const uint8_t * const             p_data);

__STATIC_INLINE void     rm_lin_stack_tp_unpack_pdu(lin_stack_instance_ctrl_t const * p_ctrl);
static lin_stack_event_t rm_lin_stack_tp_check_rx_frame(lin_stack_instance_ctrl_t * p_ctrl, uint8_t pid);
__STATIC_INLINE void     rm_lin_stack_tp_tx_error_handle(lin_stack_instance_ctrl_t const * p_ctrl);
__STATIC_INLINE void     rm_lin_stack_ld_service_handler(lin_stack_instance_ctrl_t * p_ctrl);
__STATIC_INLINE void     rm_lin_stack_ld_assign_nad_handler(lin_stack_instance_ctrl_t * p_ctrl);
__STATIC_INLINE void     rm_lin_stack_ld_assign_frame_identifier_range_handler(lin_stack_instance_ctrl_t * p_ctrl);
__STATIC_INLINE void     rm_lin_stack_ld_save_configuration_handler(lin_stack_instance_ctrl_t * p_ctrl);
static void              rm_lin_stack_ld_slave_make_response(lin_stack_instance_ctrl_t * p_ctrl,
                                                             lin_stack_ld_response_t     resp_type,
                                                             lin_stack_ld_service_id_t   sid);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/
void rm_lin_stack_lin_callback(lin_callback_args_t * p_args);

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/
const lin_stack_api_t g_lin_stack_api = /* PRQA S 1502 # Advisory R-2.8 */
{
    .open                = &RM_LIN_STACK_Open,
    .write               = &RM_LIN_STACK_Write,
    .read                = &RM_LIN_STACK_Read,
    .callbackSet         = &RM_LIN_STACK_CallbackSet,
    .close               = &RM_LIN_STACK_Close,
    .scheduleTableAssign = &RM_LIN_STACK_ScheduleTableAssign,
    .scheduleSet         = &RM_LIN_STACK_ScheduleSet,
    .scheduleTick        = &RM_LIN_STACK_ScheduleTick,
    .timeoutService      = &RM_LIN_STACK_TimeoutService,
    .sleep               = &RM_LIN_STACK_Sleep,
    .wake                = &RM_LIN_STACK_Wake,
};

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup LIN_STACK
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Initializes and opens the LIN Stack.
 *
 * Implements @ref lin_stack_api_t::open.
 *
 * @param[in]   p_ctrl     Pointer to control block. Must be declared by user. Elements set here.
 * @param[in]   p_cfg      Pointer to configuration structure. All elements of this structure must be set by user.
 *
 * @retval  FSP_SUCCESS                    LIN Stack channel opened successfully.
 * @retval  FSP_ERR_ASSERTION              Pointer to LIN control block or configuration structure is NULL.
 * @retval  FSP_ERR_ALREADY_OPEN           Control block has already been opened or channel is being used by another
 *                                         instance. Call close() then open() to reconfigure.
 *
 * @return                                 See @ref RENESAS_ERROR_CODES or functions called by this function for other
 *                                          possible return codes.
 **********************************************************************************************************************/
fsp_err_t RM_LIN_STACK_Open (lin_stack_ctrl_t * const p_ctrl, lin_stack_cfg_t const * const p_cfg) /* PRQA S 1505 # Advisory R-8.7 */
{
    lin_stack_instance_ctrl_t      * p_instance_ctrl;
    lin_stack_extended_cfg_t const * p_extend;
    fsp_err_t err = FSP_SUCCESS;

#if LIN_STACK_CFG_PARAM_CHECKING_ENABLE

    /* Check parameters */
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(p_cfg);

    p_instance_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl;               /* PRQA S 0316 # Advisory R-11.5 */
    p_extend        = (lin_stack_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ASSERT(p_extend);
    FSP_ASSERT(NULL != p_cfg->p_callback);
    FSP_ASSERT(p_extend->p_lin);
    FSP_ERROR_RETURN(LIN_STACK_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#else
    p_instance_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl;               /* PRQA S 0316 # Advisory R-11.5 */
    p_extend        = (lin_stack_extended_cfg_t const *) p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
#endif

    /* Store pointer to configuration structure */
    p_instance_ctrl->p_cfg             = p_cfg;
    p_instance_ctrl->p_callback        = p_cfg->p_callback;
    p_instance_ctrl->p_context         = p_cfg->p_context;
    p_instance_ctrl->p_lin             = p_extend->p_lin;
    p_instance_ctrl->p_callback_memory = NULL;

    /* Call API open for start set up in LIN driver */
    err = p_instance_ctrl->p_lin->p_api->open(p_instance_ctrl->p_lin->p_ctrl, p_instance_ctrl->p_lin->p_cfg);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Call API callbackSet for call callback function from LIN Driver */
    err = p_instance_ctrl->p_lin->p_api->callbackSet(p_instance_ctrl->p_lin->p_ctrl,
                                                     &rm_lin_stack_lin_callback,
                                                     p_instance_ctrl,
                                                     NULL);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    if (LIN_MODE_SLAVE == p_instance_ctrl->p_lin->p_cfg->mode)
    {
        /* Configure slave node*/
        p_instance_ctrl->configured_nad = p_extend->node_config.initial_nad;

        /* Configure protected identifier table */
        p_instance_ctrl->p_list_pids_ram = p_extend->p_list_pids_ram;
        p_instance_ctrl->num_pids        = p_extend->num_pids;
        (void) memcpy(p_instance_ctrl->p_list_pids_ram, p_extend->p_list_pids_rom, p_instance_ctrl->num_pids);
    }

    /* Set transfer mode */
    p_instance_ctrl->schedule_mode = p_extend->schedule_mode;

    /* Clear pending flag */
    p_instance_ctrl->schedule_pending        = false;
    p_instance_ctrl->schedule_active         = false;
    p_instance_ctrl->pre_schedule_active     = false;
    p_instance_ctrl->tick_counter            = 0U;
    p_instance_ctrl->sleep_request           = false;
    p_instance_ctrl->current_schedule_handle = 0U;
    p_instance_ctrl->frame_slot_idx          = 0U;
    p_instance_ctrl->st_min             = 0U;
    p_instance_ctrl->n_as_timeout       = 0U;
    p_instance_ctrl->n_cr_timeout       = 0U;
    p_instance_ctrl->n_cr_timeout_start = false;

    /* Set LIN transport layer state */
    p_instance_ctrl->tp_ctrl.tx_state   = LIN_STACK_TP_STATE_IDLE;
    p_instance_ctrl->tp_ctrl.rx_state   = LIN_STACK_TP_STATE_IDLE;
    p_instance_ctrl->tp_ctrl.tx_seq_num = 0U;
    p_instance_ctrl->tp_ctrl.rx_seq_num = 0U;

    /* Reset buffer */
    (void) memset(p_extend->tp_buffer.tp_rx_buffer, 0, p_extend->tp_buffer.tp_rx_size);
    (void) memset(p_extend->tp_buffer.tp_tx_buffer, 0, p_extend->tp_buffer.tp_tx_size);

    /* mark control block as open */
    p_instance_ctrl->open = LIN_STACK_OPEN;

    return err;
}

/*******************************************************************************************************************//**
 * Closes the LIN Stack.
 *
 * Implements @ref lin_stack_api_t::close.
 *
 * @param[in] p_ctrl  Pointer to the LIN Stack control block.
 *
 * @retval  FSP_SUCCESS              Channel successfully closed.
 * @retval  FSP_ERR_ASSERTION        Pointer to LIN Stack control block or configuration structure is NULL.
 * @retval  FSP_ERR_NOT_OPEN         The control block has not been opened.
 *
 * @return                           See @ref RENESAS_ERROR_CODES or functions called by this function for other possible
 *                                   return codes.
 **********************************************************************************************************************/
fsp_err_t RM_LIN_STACK_Close (lin_stack_ctrl_t * const p_ctrl) /* PRQA S 1505 # Advisory R-8.7 */
{
    lin_stack_instance_ctrl_t * p_instance_ctrl;
    fsp_err_t err = FSP_SUCCESS;

#if LIN_STACK_CFG_PARAM_CHECKING_ENABLE

    /* Check parameters */
    FSP_ASSERT(p_ctrl);

    p_instance_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ERROR_RETURN(LIN_STACK_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#else
    p_instance_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#endif

    /* Close the LIN Driver */
    err = p_instance_ctrl->p_lin->p_api->close(p_instance_ctrl->p_lin->p_ctrl);
    FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

    /* Clear open flag  */
    p_instance_ctrl->open = 0U;

    return err;
}

/*******************************************************************************************************************//**
 * Writes data according to the selected LIN frame.
 *
 * On successful information frame transmission, the callback is called with
 * event @ref lin_stack_event_t::LIN_STACK_EVENT_FRAME_TX_COMPLETE.
 *
 * Implements @ref lin_stack_api_t::write.
 *
 * @param[in]   p_ctrl            Pointer to control block of LIN Stack.
 * @param[in]   schedule_handle   Index of schedule in table schedule selected to process.
 * @param[in]   frame_slot_idx    Index of frame in schedule selected to process.
 *
 * @retval  FSP_SUCCESS              Data transmission started successfully.
 * @retval  FSP_ERR_NOT_OPEN         The control block has not been opened.
 * @retval  FSP_ERR_INVALID_ARGUMENT Invalid input parameter.
 * @retval  FSP_ERR_ASSERTION        Pointer to LIN Stack control block, schedule is NULL.
 * @retval  FSP_ERR_INVALID_SIZE     Input PDU size larger than TP buffer size.
 *
 * @return                           See @ref RENESAS_ERROR_CODES or functions called by this function for other
 *                                   possible return codes.
 ******************************************************************************************************************/
fsp_err_t RM_LIN_STACK_Write (lin_stack_ctrl_t * const    p_ctrl,         /* PRQA S 1505 # Advisory R-8.7 */
                              lin_stack_schedule_handle_t schedule_handle,
                              uint8_t                     frame_slot_idx) /* PRQA S 1505 # Advisory R-8.7 */
{
    lin_stack_instance_ctrl_t        * p_instance_ctrl;
    lin_stack_schedule_table_t const * p_schedule;
    fsp_err_t err;

#if LIN_STACK_CFG_PARAM_CHECKING_ENABLE

    /* Check parameters */
    FSP_ASSERT(p_ctrl);

    p_instance_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl;                                                          /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(p_instance_ctrl->p_cfg);
    FSP_ASSERT(p_instance_ctrl->p_schedule_tbl);
    lin_stack_extended_cfg_t const * p_extend = (lin_stack_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ERROR_RETURN((schedule_handle < p_instance_ctrl->num_schedule_tbl), FSP_ERR_INVALID_ARGUMENT);
    p_schedule = &p_instance_ctrl->p_schedule_tbl[schedule_handle];

    FSP_ASSERT(p_extend->tp_buffer.tp_tx_buffer);
    FSP_ERROR_RETURN(LIN_STACK_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((frame_slot_idx < p_schedule->num_frames), FSP_ERR_INVALID_ARGUMENT);
#else
    p_instance_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    p_schedule      = &p_instance_ctrl->p_schedule_tbl[schedule_handle];
#endif

    p_instance_ctrl->current_schedule_handle = schedule_handle;

    /* Write data according to the selected schedule table and frame */
    err = rm_lin_stack_frame_transmit(p_instance_ctrl, p_schedule, frame_slot_idx);

    return err;
}

/*******************************************************************************************************************//**
 * Reads data according to the selected LIN frame.
 *
 * On successful data frame reception, the callback is called with
 * event @ref lin_stack_event_t::LIN_STACK_EVENT_FRAME_RX_COMPLETE.
 *
 * Implements @ref lin_stack_api_t::read.
 *
 * @param[in]   p_ctrl            Pointer to control block of LIN Stack.
 * @param[in]   schedule_handle   Index of schedule in table schedule selected to process.
 * @param[in]   frame_slot_idx    Index of frame in schedule selected to process.
 *
 * @retval  FSP_SUCCESS              Data reception started successfully.
 * @retval  FSP_ERR_NOT_OPEN         The control block has not been opened.
 * @retval  FSP_ERR_INVALID_ARGUMENT Invalid input parameter.
 * @retval  FSP_ERR_ASSERTION        Pointer to LIN Stack control block, schedule is NULL.
 *
 * @return                           See @ref RENESAS_ERROR_CODES or functions called by this function for other
 *                                   possible return codes.
 **********************************************************************************************************************/
fsp_err_t RM_LIN_STACK_Read (lin_stack_ctrl_t * const    p_ctrl,         /* PRQA S 1505 # Advisory R-8.7 */
                             lin_stack_schedule_handle_t schedule_handle,
                             uint8_t                     frame_slot_idx) /* PRQA S 1505 # Advisory R-8.7 */
{
    lin_stack_instance_ctrl_t        * p_instance_ctrl;
    lin_stack_schedule_table_t const * p_schedule;
    fsp_err_t err;

#if LIN_STACK_CFG_PARAM_CHECKING_ENABLE
    lin_stack_extended_cfg_t const * p_extend;

    /* Check parameters */
    FSP_ASSERT(p_ctrl);
    p_instance_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl;                         /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(p_instance_ctrl->p_schedule_tbl);
    p_extend = (lin_stack_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ERROR_RETURN((schedule_handle < p_instance_ctrl->num_schedule_tbl), FSP_ERR_INVALID_ARGUMENT);
    p_schedule = &p_instance_ctrl->p_schedule_tbl[schedule_handle];

    FSP_ASSERT(p_extend->tp_buffer.tp_rx_buffer);
    FSP_ERROR_RETURN(LIN_STACK_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((frame_slot_idx < p_schedule->num_frames), FSP_ERR_INVALID_ARGUMENT);
#else
    p_instance_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    p_schedule      = &p_instance_ctrl->p_schedule_tbl[schedule_handle];
#endif

    p_instance_ctrl->current_schedule_handle = schedule_handle;

    /* Read data according to the selected schedule table and frame */
    err = rm_lin_stack_frame_receive(p_instance_ctrl, p_schedule, frame_slot_idx);

    return err;
}

/*******************************************************************************************************************//**
 * Updates the user callback and has option of providing memory for callback structure.
 *
 * Implements @ref lin_stack_api_t::callbackSet.
 *
 * @param[in]   p_api_ctrl   Pointer to the LIN Stack control block.
 * @param[in]   p_callback   Callback function
 * @param[in]   p_context    Pointer to send to callback function
 * @param[in]   p_callback_memory   Pointer to memory for callback structure
 *
 * @retval  FSP_SUCCESS                  Callback updated successfully.
 * @retval  FSP_ERR_ASSERTION            Pointer to LIN control block or callback is NULL.
 * @retval  FSP_ERR_NOT_OPEN             The control block has not been opened.
 **********************************************************************************************************************/
fsp_err_t RM_LIN_STACK_CallbackSet (lin_stack_ctrl_t * const          p_api_ctrl,        /* PRQA S 1505 # Advisory R-8.7 */
                                    void (                          * p_callback)(lin_stack_callback_args_t * p_args),
                                    void * const                      p_context,
                                    lin_stack_callback_args_t * const p_callback_memory) /* PRQA S 1505 # Advisory R-8.7 */
{
    lin_stack_instance_ctrl_t * p_instance_ctrl;
#if LIN_STACK_CFG_PARAM_CHECKING_ENABLE

    /* Check parameters */
    FSP_ASSERT(p_api_ctrl);
    p_instance_ctrl = (lin_stack_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(NULL != p_callback);
    FSP_ERROR_RETURN(LIN_STACK_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#else
    p_instance_ctrl = (lin_stack_instance_ctrl_t *) p_api_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#endif

    /* Store callback and context */
    p_instance_ctrl->p_callback        = p_callback;
    p_instance_ctrl->p_context         = p_context;
    p_instance_ctrl->p_callback_memory = p_callback_memory;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Assigns Schedule table for LIN Stack instance.
 *
 * @param[in]   p_ctrl          Control block set in @ref lin_stack_api_t::open call for this instance.
 * @param[in]   p_schedule_tbl  Pointer schedule table selected to process.
 * @param[in]   num_schedule    Number of schedule in table.
 *
 * @retval  FSP_SUCCESS              Schedule table assigned successfully.
 * @retval  FSP_ERR_NOT_OPEN         The control block has not been opened.
 * @retval  FSP_ERR_INVALID_ARGUMENT Invalid input parameter.
 * @retval  FSP_ERR_ASSERTION        Pointer to LIN Stack control block, schedule is NULL.
 **********************************************************************************************************************/
fsp_err_t RM_LIN_STACK_ScheduleTableAssign (lin_stack_ctrl_t * const           p_ctrl,       /* PRQA S 1505 # Advisory R-8.7 */
                                            lin_stack_schedule_table_t * const p_schedule_tbl,
                                            uint8_t                            num_schedule) /* PRQA S 1505 # Advisory R-8.7 */
{
    lin_stack_instance_ctrl_t * p_instance_ctrl;

#if LIN_STACK_CFG_PARAM_CHECKING_ENABLE

    /* Check parameters */
    FSP_ASSERT(p_ctrl);
    FSP_ASSERT(p_schedule_tbl);

    p_instance_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ERROR_RETURN((num_schedule > 0U), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN(LIN_STACK_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#else
    p_instance_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#endif

    /* Assign schedule for instance */
    p_instance_ctrl->p_schedule_tbl      = p_schedule_tbl;
    p_instance_ctrl->num_schedule_tbl    = num_schedule;
    p_instance_ctrl->schedule_active     = false;
    p_instance_ctrl->pre_schedule_active = false;

    /* Set schedule for slave */
    if (p_instance_ctrl->p_lin->p_cfg->mode != LIN_MODE_MASTER)
    {
        p_instance_ctrl->current_schedule_handle = 0U;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Switch schedule according to selected schedule.
 *
 * Implements @ref lin_stack_api_t::scheduleSet.
 *
 * @param[in]   p_ctrl            Pointer to control block of LIN Stack.
 * @param[in]   schedule_handle   Index of schedule in table schedule selected to process.
 * @param[in]   frame_slot_idx    Index of frame in schedule selected to process.
 *
 * @retval  FSP_SUCCESS              Schedule set successfully.
 * @retval  FSP_ERR_NOT_OPEN         The control block has not been opened.
 * @retval  FSP_ERR_INVALID_ARGUMENT Invalid input parameter.
 * @retval  FSP_ERR_ASSERTION        Pointer to LIN Stack control block, schedule is NULL.
 **********************************************************************************************************************/
fsp_err_t RM_LIN_STACK_ScheduleSet (lin_stack_ctrl_t * const    p_ctrl,         /* PRQA S 1505 # Advisory R-8.7 */
                                    lin_stack_schedule_handle_t schedule_handle,
                                    uint8_t                     frame_slot_idx) /* PRQA S 1505 # Advisory R-8.7 */
{
    lin_stack_instance_ctrl_t * p_instance_ctrl;

#if LIN_STACK_CFG_PARAM_CHECKING_ENABLE

    /* Check parameters */
    FSP_ASSERT(p_ctrl);

    p_instance_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ASSERT(p_instance_ctrl->p_schedule_tbl);
    FSP_ERROR_RETURN(LIN_STACK_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((LIN_MODE_MASTER == p_instance_ctrl->p_lin->p_cfg->mode), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((p_instance_ctrl->num_schedule_tbl > schedule_handle), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((p_instance_ctrl->p_schedule_tbl[schedule_handle].num_frames > frame_slot_idx) ||
                     (0U == p_instance_ctrl->p_schedule_tbl[schedule_handle].num_frames),
                     FSP_ERR_INVALID_ARGUMENT);
#else
    p_instance_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#endif

    /* Update new schedule */
    p_instance_ctrl->next_schedule_handle = schedule_handle;
    p_instance_ctrl->next_frame_slot_idx  = frame_slot_idx;
    p_instance_ctrl->schedule_pending     =
        (LIN_STACK_SCHEDULE_NULL != p_instance_ctrl->p_schedule_tbl[schedule_handle].schedule_type);
    p_instance_ctrl->schedule_active = p_instance_ctrl->schedule_pending;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Start schedule according to selected schedule.
 *
 * Implements @ref lin_stack_api_t::scheduleTick.
 *
 * @param[in]   p_ctrl                Pointer to control block of LIN Stack.
 *
 * @retval  FSP_SUCCESS               The new frame slot has successfully scheduled.
 * @retval  FSP_ERR_IN_USE            The current frame slot is running.
 * @retval  FSP_ERR_NOT_OPEN          The control block has not been opened.
 * @retval  FSP_ERR_INVALID_ARGUMENT  Invalid input parameter.
 * @retval  FSP_ERR_ASSERTION         Pointer to LIN Stack control block, schedule is NULL.
 * @retval  FSP_ERR_ABORTED           The current schedule has been aborted or there is no frame in schedule has been assigned.
 *
 **********************************************************************************************************************/
fsp_err_t RM_LIN_STACK_ScheduleTick (lin_stack_ctrl_t * const p_ctrl) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;
    lin_stack_instance_ctrl_t        * p_lin_stack_ctrl;
    lin_stack_schedule_table_t const * p_schedule;
    lin_stack_extended_cfg_t const   * p_extend;
    uint32_t timeout_counter;

#if LIN_STACK_CFG_PARAM_CHECKING_ENABLE

    /* Check parameters */
    FSP_ASSERT(p_ctrl);

    p_lin_stack_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl;                                 /* PRQA S 0316 # Advisory R-11.5 */
    p_extend         = (lin_stack_extended_cfg_t const *) p_lin_stack_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    p_schedule       = &p_lin_stack_ctrl->p_schedule_tbl[p_lin_stack_ctrl->current_schedule_handle];

    FSP_ASSERT(p_extend);
    FSP_ASSERT(p_lin_stack_ctrl->p_schedule_tbl);
    FSP_ERROR_RETURN(LIN_STACK_OPEN == p_lin_stack_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((LIN_MODE_MASTER == p_lin_stack_ctrl->p_lin->p_cfg->mode), FSP_ERR_INVALID_ARGUMENT);
#else
    p_lin_stack_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl;                                 /* PRQA S 0316 # Advisory R-11.5 */
    p_extend         = (lin_stack_extended_cfg_t const *) p_lin_stack_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    p_schedule       = &p_lin_stack_ctrl->p_schedule_tbl[p_lin_stack_ctrl->current_schedule_handle];
#endif

    /* Calculate timeout counter */
    if ((true == p_lin_stack_ctrl->schedule_active) && (true == p_lin_stack_ctrl->schedule_pending) &&
        (false == p_lin_stack_ctrl->pre_schedule_active))
    {
        /* First schedule is activated */
        timeout_counter = p_schedule->p_frame_info[p_lin_stack_ctrl->frame_slot_idx].timeout_slot;
        p_lin_stack_ctrl->pre_schedule_active = true;
    }
    else
    {
        timeout_counter = p_lin_stack_ctrl->tick_counter;
    }

    /* Increment tick counter */
    p_lin_stack_ctrl->tick_counter += 1U;

    /* Check if the current frame has timed out */
    if (p_schedule->p_frame_info[p_lin_stack_ctrl->frame_slot_idx].timeout_slot <= timeout_counter)
    {
        p_lin_stack_ctrl->tick_counter = 0U;

        /* Check if sleep mode is requested */
        if (p_lin_stack_ctrl->sleep_request)
        {
            /* Update status */
            p_lin_stack_ctrl->sleep_request           = false;
            p_lin_stack_ctrl->p_schedule_tbl          = p_extend->p_sleep_schedule_tbl;
            p_lin_stack_ctrl->current_schedule_handle = 0U;
            p_lin_stack_ctrl->frame_slot_idx          = 0U;
        }
        else
        {
            /* Check schedule pending to update the new schedule table when required */
            if (true == p_lin_stack_ctrl->schedule_pending)
            {
                p_lin_stack_ctrl->current_schedule_handle = p_lin_stack_ctrl->next_schedule_handle;
                p_lin_stack_ctrl->frame_slot_idx          = p_lin_stack_ctrl->next_frame_slot_idx;
                p_lin_stack_ctrl->start_frame_idx         = p_lin_stack_ctrl->next_frame_slot_idx;
                p_lin_stack_ctrl->schedule_pending        = false;
            }
            else
            {
                /* Update frame slot index */
                p_lin_stack_ctrl->frame_slot_idx += 1U;

                /* Check frame slot index reach the end */
                if (p_lin_stack_ctrl->frame_slot_idx >= p_schedule->num_frames)
                {
                    p_lin_stack_ctrl->frame_slot_idx = 0U;
                }

                /* Check and handle frame slot index reach the start for one shot mode */
                if ((LIN_STACK_SCH_ONESHOT == p_lin_stack_ctrl->schedule_mode) &&
                    (p_lin_stack_ctrl->start_frame_idx == p_lin_stack_ctrl->frame_slot_idx))
                {
                    /* Update status */
                    p_lin_stack_ctrl->schedule_active = false;

                    /* Cancel schedule */
                    return FSP_ERR_ABORTED;
                }
            }

            /* Check schedule NULL */
            if (RM_LIN_STACK_NUMBER_FRAME_SCHEDULE_NULL ==
                p_lin_stack_ctrl->p_schedule_tbl[p_lin_stack_ctrl->current_schedule_handle].num_frames)
            {
                /* Update status */
                p_lin_stack_ctrl->schedule_active = false;

                /* Cancel schedule */
                return FSP_ERR_ABORTED;
            }
        }

        p_schedule = &p_lin_stack_ctrl->p_schedule_tbl[p_lin_stack_ctrl->current_schedule_handle];

        if (true == p_lin_stack_ctrl->schedule_active)
        {
            if (LIN_STACK_FRAME_DIR_PUB == p_schedule->p_frame_info[p_lin_stack_ctrl->frame_slot_idx].frame_dir)
            {
                /* Write frame */
                err = rm_lin_stack_frame_transmit(p_lin_stack_ctrl, p_schedule, p_lin_stack_ctrl->frame_slot_idx);
            }
            else
            {
                /* Read frame */
                err = rm_lin_stack_frame_receive(p_lin_stack_ctrl, p_schedule, p_lin_stack_ctrl->frame_slot_idx);
            }
        }
        else
        {
            err = FSP_ERR_ABORTED;
        }

        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);
    }
    else
    {
        /* Increment separator timeout counter */
        uint32_t tmp_st_min = p_lin_stack_ctrl->st_min;
        tmp_st_min++;
        p_lin_stack_ctrl->st_min = tmp_st_min;

        /* Check if separator timeout counter reach the end */
        if (((LIN_STACK_TP_STATE_IN_PROGRESS == p_lin_stack_ctrl->tp_ctrl.tx_state) ||
             (LIN_STACK_TP_STATE_IN_PROGRESS == p_lin_stack_ctrl->tp_ctrl.rx_state)) &&
            (p_lin_stack_ctrl->st_min >= p_schedule->p_frame_info->st_min))
        {
            if (LIN_STACK_FRAME_DIR_PUB == p_schedule->p_frame_info[p_lin_stack_ctrl->frame_slot_idx].frame_dir)
            {
                /* Write CF frame */
                err =
                    rm_lin_stack_tp_tx_cf(p_lin_stack_ctrl,
                                          &p_schedule->p_frame_info[p_lin_stack_ctrl->frame_slot_idx]);
            }
            else
            {
                /* Read CF frame */
                err =
                    rm_lin_stack_tp_rx_cf(p_lin_stack_ctrl,
                                          &p_schedule->p_frame_info[p_lin_stack_ctrl->frame_slot_idx]);
            }
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Checks if the current frame has timed out and update timeout counter.
 *
 * Implements @ref lin_stack_api_t::timeoutService.
 *
 * @param[in]   p_ctrl               Pointer to control block of LIN Stack.
 *
 * @retval  FSP_SUCCESS              Timeout service completed successfully.
 * @retval  FSP_ERR_NOT_OPEN         The control block has not been opened.
 * @retval  FSP_ERR_ASSERTION        Pointer to LIN Stack control block, schedule is NULL.
 **********************************************************************************************************************/
fsp_err_t RM_LIN_STACK_TimeoutService (lin_stack_ctrl_t * const p_ctrl) /* PRQA S 1505 # Advisory R-8.7 */
{
    lin_stack_instance_ctrl_t        * p_instance_ctrl;
    lin_stack_schedule_table_t const * p_schedule;

#if LIN_STACK_CFG_PARAM_CHECKING_ENABLE

    /* Check parameters */
    FSP_ASSERT(p_ctrl);

    p_instance_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    p_schedule      = &p_instance_ctrl->p_schedule_tbl[p_instance_ctrl->current_schedule_handle];

    FSP_ASSERT(p_instance_ctrl->p_schedule_tbl);
    FSP_ERROR_RETURN(LIN_STACK_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#else
    p_instance_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    p_schedule      = &p_instance_ctrl->p_schedule_tbl[p_instance_ctrl->current_schedule_handle];
#endif

    if (LIN_STACK_FRAME_DIAG == p_schedule->p_frame_info[p_instance_ctrl->frame_slot_idx].frame_type)
    {
        /* Increase N_AS timeout */
        if (LIN_STACK_FRAME_DIR_PUB == p_schedule->p_frame_info[p_instance_ctrl->frame_slot_idx].frame_dir)
        {
            uint16_t temp_n_as_timeout = p_instance_ctrl->n_as_timeout;
            temp_n_as_timeout++;
            p_instance_ctrl->n_as_timeout = temp_n_as_timeout;
        }

        /* Increase N_CR timeout */
        if ((LIN_STACK_FRAME_DIR_SUB == p_schedule->p_frame_info[p_instance_ctrl->frame_slot_idx].frame_dir) &&
            (true == p_instance_ctrl->n_cr_timeout_start))
        {
            uint16_t temp_n_cr_timeout = p_instance_ctrl->n_cr_timeout;
            temp_n_cr_timeout++;
            p_instance_ctrl->n_cr_timeout = temp_n_cr_timeout;
        }
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Node configuration and identification service
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Upper layer sends a request assign node address.
 *
 * Master node only
 * This call assigns the NAD (node diagnostic address) of all slave nodes that matches
 * the initial_NAD, the supplier ID and the function ID. The new NAD of the slave node
 * will be new_NAD
 *
 * @param[in]   p_ctrl             Control block set in @ref lin_stack_api_t::open call for this instance.
 * @param[in]   initial_nad        Address of node will receive this request.
 * @param[in]   supplier_id        Supplier identifier  of node will receive this request.
 * @param[in]   function_id        Function identifier of node will receive this request.
 * @param[in]   new_nad            New address of node process this request.
 *
 * @retval  FSP_SUCCESS              Assign NAD request sent successfully.
 * @retval  FSP_ERR_NOT_OPEN         The control block has not been opened.
 * @retval  FSP_ERR_INVALID_ARGUMENT Invalid input parameter.
 * @retval  FSP_ERR_ASSERTION        Pointer to LIN Stack control block is NULL.
 *
 * @return                           See @ref RENESAS_ERROR_CODES or functions called by this function for other
 *                                   possible return codes.
 **********************************************************************************************************************/
fsp_err_t RM_LIN_STACK_LdAssignNad (lin_stack_ctrl_t * const p_ctrl,  /* PRQA S 1505, 1503 # Advisory R-8.7 , DP_MSR_R-2.1_UC1 */
                                    uint8_t                  initial_nad,
                                    uint16_t                 supplier_id,
                                    uint16_t                 function_id,
                                    uint8_t                  new_nad) /* PRQA S 1505 # Advisory R-8.7 */
{
    lin_stack_instance_ctrl_t * p_instance_ctrl;

#if LIN_STACK_CFG_PARAM_CHECKING_ENABLE

    /* Check parameters */
    FSP_ASSERT(p_ctrl);
    p_instance_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ERROR_RETURN(LIN_STACK_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((LIN_MODE_MASTER == p_instance_ctrl->p_lin->p_cfg->mode), FSP_ERR_INVALID_ARGUMENT);
#else
    p_instance_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#endif

    /* Make service data buffer */
    uint8_t buffer[6U] = {0U, 0U, 0U, 0U, 0U, 0U};
    buffer[0U] = (uint8_t) LIN_STACK_LD_SERVICE_ID_ASSIGN_NAD;
    buffer[1U] = (uint8_t) ((supplier_id >> 8U) & RM_LIN_STACK_SUPP_ID);
    buffer[2U] = (uint8_t) (supplier_id & RM_LIN_STACK_SUPP_ID);
    buffer[3U] = (uint8_t) ((function_id >> 8U) & RM_LIN_STACK_FUNC_ID);
    buffer[4U] = (uint8_t) (function_id & RM_LIN_STACK_FUNC_ID);
    buffer[5U] = new_nad;

    /* Send to transport layer */
    rm_lin_stack_ldsendmessage(p_instance_ctrl, 6U, initial_nad, buffer); /* PRQA S 1505 # Advisory R-8.7 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Upper layer sends a request assign list protected identifier.
 *
 * Master node only
 * This call assigns the protected identifier of up to four frames in the slave node with the
 * addressed NAD. The PIDs parameter shall be four bytes long, each byte shall contain
 * a PID, do not care or unassign value
 * @param[in]   p_ctrl          Control block set in @ref lin_stack_api_t::open call for this instance.
 * @param[in]   nad             NAD of the node that will receive this request.
 * @param[in]   start_index     The number for candidate start assign identifier.
 * @param[in]   p_pids          The list protected identifier used to assign.
 *
 * @retval  FSP_SUCCESS              Assign PIDs request sent successfully.
 * @retval  FSP_ERR_NOT_OPEN         The control block has not been opened.
 * @retval  FSP_ERR_INVALID_ARGUMENT Invalid input parameter.
 * @retval  FSP_ERR_ASSERTION        Pointer to LIN Stack control block, pids is NULL.
 *
 * @return                           See @ref RENESAS_ERROR_CODES or functions called by this function for other
 *                                   possible return codes.
 **********************************************************************************************************************/
fsp_err_t RM_LIN_STACK_LdAssignFrameIdRange (lin_stack_ctrl_t * const p_ctrl, /* PRQA S 1505, 1503 # Advisory R-8.7 , DP_MSR_R-2.1_UC1 */
                                             uint8_t                  nad,
                                             uint8_t                  start_index,
                                             const uint8_t * const    p_pids) /* PRQA S 1505 # Advisory R-8.7 */
{
    lin_stack_instance_ctrl_t * p_instance_ctrl;

#if LIN_STACK_CFG_PARAM_CHECKING_ENABLE

    /* Check parameters */
    FSP_ASSERT(p_ctrl);
    p_instance_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ASSERT(p_pids);
    FSP_ERROR_RETURN(LIN_STACK_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((LIN_MODE_MASTER == p_instance_ctrl->p_lin->p_cfg->mode), FSP_ERR_INVALID_ARGUMENT);
#else
    p_instance_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#endif

    /* Make service data buffer */
    uint8_t buffer[6U] = {0U, 0U, 0U, 0U, 0U, 0U};
    buffer[0U] = (uint8_t) LIN_STACK_LD_SERVICE_ID_ASSIGN_FRAME_IDENTIFIER_RANGE;
    buffer[1U] = start_index;
    buffer[2U] = p_pids[0U];
    buffer[3U] = p_pids[1U];
    buffer[4U] = p_pids[2U];
    buffer[5U] = p_pids[3U];

    /* Send to transport layer */
    rm_lin_stack_ldsendmessage(p_instance_ctrl, 6U, nad, buffer); /* PRQA S 1505 # Advisory R-8.7 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Upper layer sends a request save current configuration.
 * @param[in]   p_ctrl     Control block set in @ref lin_stack_api_t::open call for this instance.
 * @param[in]   nad        NAD of the node that will receive this request.
 *
 * Master only
 * This call will make a save configuration request to a specific slave node with the given
 * NAD, or to all slave nodes if NAD is set to broadcast.
 * @retval  FSP_SUCCESS              Save configuration request sent successfully.
 * @retval  FSP_ERR_NOT_OPEN         The control block has not been opened.
 * @retval  FSP_ERR_INVALID_ARGUMENT Invalid input parameter.
 * @retval  FSP_ERR_ASSERTION        Pointer to LIN Stack control block is NULL.
 *
 * @return                           See @ref RENESAS_ERROR_CODES or functions called by this function for other
 *                                   possible return codes.
 **********************************************************************************************************************/
fsp_err_t RM_LIN_STACK_LdSaveConfiguration (lin_stack_ctrl_t * const p_ctrl, uint8_t nad) /* PRQA S 1505, 1503 # Advisory R-8.7 , DP_MSR_R-2.1_UC1 */
{
    lin_stack_instance_ctrl_t * p_instance_ctrl;

#if LIN_STACK_CFG_PARAM_CHECKING_ENABLE

    /* Check parameters */
    FSP_ASSERT(p_ctrl);
    p_instance_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    FSP_ERROR_RETURN(LIN_STACK_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((LIN_MODE_MASTER == p_instance_ctrl->p_lin->p_cfg->mode), FSP_ERR_INVALID_ARGUMENT);
#else
    p_instance_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#endif

    /* Make service data buffer */
    uint8_t buffer = (uint8_t) LIN_STACK_LD_SERVICE_ID_SAVE_CONFIGURATION;

    /* Send to transport layer */
    rm_lin_stack_ldsendmessage(p_instance_ctrl, 1U, nad, &buffer);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Dynamic node configuration for NAD and PIDs used after initialize.
 *
 * Slave node only
 * This call will not transport anything on the bus.
 * The function will configure the NAD and the PIDs according to the configuration given
 * by data. The intended usage is to restore a saved configuration or set an initial configuration
 * (e.g. coded by I/O pins). The function shall be called after calling l_ifc_init.
 * The caller shall set the size of the data area before calling the function.
 *
 * @param[in]   p_ctrl           Pointer to control block of LIN Stack.
 * @param[in]   p_data           Data containing NAD and PIDs to configure.
 * @param[in]   length           Length of data.
 *
 * @retval  FSP_SUCCESS              Configuration set successfully.
 * @retval  FSP_ERR_NOT_OPEN         The control block has not been opened.
 * @retval  FSP_ERR_INVALID_ARGUMENT Invalid input parameter.
 * @retval  FSP_ERR_ASSERTION        Pointer to LIN Stack control block, schedule is NULL.
 **********************************************************************************************************************/
fsp_err_t RM_LIN_STACK_LdConfigurationSet (lin_stack_ctrl_t * const p_ctrl, /* PRQA S 1505, 1503 # Advisory R-8.7 , DP_MSR_R-2.1_UC1 */
                                           const uint8_t * const    p_data,
                                           uint16_t                 length) /* PRQA S 1503 # Advisory R-2.1 */
{
    lin_stack_instance_ctrl_t        * p_instance_ctrl;
    lin_stack_schedule_table_t const * p_schedule;

#if LIN_STACK_CFG_PARAM_CHECKING_ENABLE

    /* Check parameters */
    FSP_ASSERT(p_ctrl);
    p_instance_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    p_schedule = &p_instance_ctrl->p_schedule_tbl[RM_LIN_STACK_SLAVE_SCHEDULE];

    FSP_ASSERT(p_instance_ctrl->p_schedule_tbl);
    FSP_ERROR_RETURN(LIN_STACK_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((LIN_MODE_MASTER == p_instance_ctrl->p_lin->p_cfg->mode), FSP_ERR_INVALID_ARGUMENT);
#else
    p_instance_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
    p_schedule      = &p_instance_ctrl->p_schedule_tbl[RM_LIN_STACK_SLAVE_SCHEDULE];
#endif

    /* Set initialize state */
    p_instance_ctrl->ld_configure_set_state = LIN_STACK_LD_CONFIGURE_DATA_ERROR;

    /* Get number of frame */
    uint8_t num_frames = p_schedule->num_frames;

    /* Check number of frame */
    if (length <= num_frames)
    {
        /* Update status*/
        p_instance_ctrl->ld_configure_set_state = LIN_STACK_LD_CONFIGURE_LENGTH_NOT_CORRECT;
    }
    else
    {
        /* Assign nad from configure request */
        p_instance_ctrl->configured_nad = p_data[0U];

        /* Assign PID from configure request */
        for (uint8_t frame_idx = 0U; frame_idx < num_frames; frame_idx++)
        {
            p_instance_ctrl->p_list_pids_ram[frame_idx]       = p_data[frame_idx + 1U];
            p_schedule->p_frame_info[frame_idx].frame_slot.id = p_data[frame_idx + 1U] & LIN_STACK_PRV_ID_MSK;
        }

        /* Update status*/
        p_instance_ctrl->ld_configure_set_state = LIN_STACK_LD_CONFIGURE_SET_OK;
    }

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Master node sends a request to sleep.
 *
 * Master node only
 * This call will make a sleep request to all slave nodes. The master node will enter sleep mode after sending the request successfully.
 *
 * @param[in]   p_ctrl           Pointer to control block of LIN Stack.
 *
 * @retval  FSP_SUCCESS              Master request send  the sleep command successfully.
 * @retval  FSP_ERR_NOT_OPEN         The control block has not been opened.
 * @retval  FSP_ERR_INVALID_ARGUMENT Invalid input parameter.
 * @retval  FSP_ERR_ASSERTION        Pointer to LIN Stack control block, schedule is NULL.
 **********************************************************************************************************************/
fsp_err_t RM_LIN_STACK_Sleep (lin_stack_ctrl_t * const p_ctrl) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err = FSP_SUCCESS;
    lin_stack_instance_ctrl_t      * p_lin_stack_ctrl;
    lin_stack_extended_cfg_t const * p_extend;

#if LIN_STACK_CFG_PARAM_CHECKING_ENABLE

    /* Check parameters */
    FSP_ASSERT(p_ctrl);
    p_lin_stack_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl;                                                      /* PRQA S 0316 # Advisory R-11.5 */

    p_extend = (lin_stack_extended_cfg_t const *) p_lin_stack_ctrl->p_cfg->p_extend;                              /* PRQA S 0316 # Advisory R-11.5 */
    rlin3_lin_instance_ctrl_t const * p_lin_ctrl = (rlin3_lin_instance_ctrl_t *) p_lin_stack_ctrl->p_lin->p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ASSERT(p_extend);
    FSP_ASSERT(p_lin_ctrl);
    FSP_ERROR_RETURN(LIN_STACK_OPEN == p_lin_stack_ctrl->open, FSP_ERR_NOT_OPEN);
    FSP_ERROR_RETURN((LIN_MODE_MASTER == p_lin_stack_ctrl->p_lin->p_cfg->mode), FSP_ERR_INVALID_ARGUMENT);
    FSP_ERROR_RETURN((RLIN3_LIN_MODE_OPERATION == p_lin_ctrl->status), FSP_ERR_INVALID_ARGUMENT);
#else
    p_lin_stack_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl;                                 /* PRQA S 0316 # Advisory R-11.5 */
    p_extend         = (lin_stack_extended_cfg_t const *) p_lin_stack_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
#endif

    /* If the schedule is active, set sleep request flag and sleep will be scheduled after current schedule is completed. */
    if (p_lin_stack_ctrl->schedule_active)
    {
        p_lin_stack_ctrl->sleep_request = true;
    }
    else
    {
        /* Assign sleep schedule*/
        err = RM_LIN_STACK_ScheduleTableAssign(p_lin_stack_ctrl, p_extend->p_sleep_schedule_tbl, 1U);

        FSP_ERROR_RETURN(FSP_SUCCESS == err, err);

        /* Transmit sleep command */
        err = rm_lin_stack_frame_transmit(p_lin_stack_ctrl, p_extend->p_sleep_schedule_tbl, 0U);
    }

    return err;
}

/*******************************************************************************************************************//**
 * Master/Slave node send a wake-up signal.
 *
 * The function will transmit one wake up signal. The wake up signal will be transmitted directly when this function is called.
 * @param[in]   p_ctrl           Pointer to control block of LIN Stack.
 *
 * @retval  FSP_SUCCESS              Master/Slave node send the wake-up signal successfully.
 * @retval  FSP_ERR_NOT_OPEN         The control block has not been opened.
 * @retval  FSP_ERR_ASSERTION        Pointer to LIN Stack control block, schedule is NULL.
 **********************************************************************************************************************/
fsp_err_t RM_LIN_STACK_Wake (lin_stack_ctrl_t * const p_ctrl) /* PRQA S 1505, 3673 # Advisory R-8.7 , Advisory R-8.13 */
{
    lin_stack_instance_ctrl_t const * p_lin_stack_ctrl;
    fsp_err_t err = FSP_SUCCESS;

#if LIN_STACK_CFG_PARAM_CHECKING_ENABLE

    /* Check parameters */
    FSP_ASSERT(p_ctrl);
    p_lin_stack_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */

    FSP_ERROR_RETURN(LIN_STACK_OPEN == p_lin_stack_ctrl->open, FSP_ERR_NOT_OPEN);
#else
    p_lin_stack_ctrl = (lin_stack_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Advisory R-11.5 */
#endif

    err = R_RLIN3_LIN_WakeupSend(p_lin_stack_ctrl->p_lin->p_ctrl);

    return err;
}

/*******************************************************************************************************************//**
 * @} (end addtogroup LIN_STACK)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * @brief Master/Slave node send a frame.
 *
 * @param[in]   p_ctrl           Pointer to control block of LIN Stack.
 * @param[in]   p_schedule       Pointer to schedule table.
 * @param[in]   frame_slot_idx   Index of frame slot.
 *
 * @retval  FSP_SUCCESS          Master/Slave node send the frame successfully.
 * @return                       See @ref RENESAS_ERROR_CODES or functions called by this function for other
 *                               possible return codes.
 **********************************************************************************************************************/
static fsp_err_t rm_lin_stack_frame_transmit (lin_stack_instance_ctrl_t        * p_ctrl,
                                              lin_stack_schedule_table_t const * p_schedule,
                                              uint8_t                            frame_slot_idx)
{
    fsp_err_t err;

    /* Handle diagnostic frame */
    if (LIN_STACK_FRAME_DIAG == p_schedule->p_frame_info[frame_slot_idx].frame_type)
    {
        err = rm_lin_stack_tp_tx(p_ctrl, &p_schedule->p_frame_info[frame_slot_idx]);

        if (FSP_SUCCESS == err)
        {
            p_ctrl->n_as_timeout = 0U;
        }
    }
    /* Handle unconditional frame */
    else
    {
        /* Call write function interface */
        err = p_ctrl->p_lin->p_api->write(p_ctrl->p_lin->p_ctrl, &p_schedule->p_frame_info[frame_slot_idx].frame_slot);
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Master/Slave node receive a frame.
 *
 * @param[in]   p_ctrl           Pointer to control block of LIN Stack.
 * @param[in]   p_schedule       Pointer to schedule table.
 * @param[in]   frame_slot_idx   Index of frame slot.
 *
 * @retval  FSP_SUCCESS          Master/Slave node receive the frame successfully.
 * @return                       See @ref RENESAS_ERROR_CODES or functions called by this function for other
 *                               possible return codes.
 **********************************************************************************************************************/
__STATIC_INLINE fsp_err_t rm_lin_stack_frame_receive (lin_stack_instance_ctrl_t        * p_ctrl,
                                                      lin_stack_schedule_table_t const * p_schedule,
                                                      uint8_t                            frame_slot_idx)
{
    fsp_err_t err;

    /* Handle transport layer with diagnostic frame */
    if (LIN_STACK_FRAME_DIAG == p_schedule->p_frame_info[frame_slot_idx].frame_type)
    {
        /* Pack convert n_sdu to n_pdu and push to transport layer buffer */
        err = rm_lin_stack_tp_rx(p_ctrl, &p_schedule->p_frame_info[frame_slot_idx]);

        /* Reset receive counter */
        p_ctrl->n_cr_timeout_start = false;
    }
    else
    {
        /* call read function interface */
        err = p_ctrl->p_lin->p_api->read(p_ctrl->p_lin->p_ctrl, &p_schedule->p_frame_info[frame_slot_idx].frame_slot);
    }

    return err;
}

/*******************************************************************************************************************//**
 * Calls user callback.
 *
 * @param[in]     p_ctrl        LIN Stack control
 * @param[in]     p_args        Pointer to arguments on stack
 **********************************************************************************************************************/
static void rm_lin_stack_call_callback (lin_stack_instance_ctrl_t const * p_ctrl, lin_stack_callback_args_t * p_args)
{
    lin_stack_callback_args_t args;

    /* Store callback arguments in memory provided by user if available. */
    lin_stack_callback_args_t * p_args_memory = p_ctrl->p_callback_memory;
    if (NULL == p_args_memory)
    {
        /* Use provided args struct on stack */
        p_args_memory = p_args;
    }
    else
    {
        /* Save current arguments on the stack in case this is a nested interrupt. */
        args = *p_args_memory;

        /* Copy the stacked args to callback memory */
        *p_args_memory = *p_args;
    }

    if (NULL != p_ctrl->p_callback)
    {
        p_ctrl->p_callback(p_args_memory);
    }

    if (NULL != p_ctrl->p_callback_memory)
    {
        /* Restore callback memory in case this is a nested interrupt. */
        *p_ctrl->p_callback_memory = args;
    }
}

/*******************************************************************************************************************//**
 * Convert data from N_PDU to N_SDU format.
 *
 * @param[in]   p_ctrl      Pointer to control block of LIN Stack.
 **********************************************************************************************************************/
__STATIC_INLINE void rm_lin_stack_tp_unpack_pdu (lin_stack_instance_ctrl_t const * p_ctrl)
{
    /* The N_PDU buffer is parsed byte by byte in frame order, so the walking pointers below are advanced
     * frame by frame */

    lin_stack_extended_cfg_t const * p_extend = (lin_stack_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint16_t        message_size              = rm_lin_stack_calculate_num_msg_pdu(p_ctrl->tp_ctrl.msg_size);
    uint8_t const * p_tp_pdu_buff             = p_extend->tp_buffer.tp_rx_buffer;
    uint8_t       * p_tp_sdu_buff             =
        p_ctrl->p_schedule_tbl[p_ctrl->current_schedule_handle].p_frame_info[p_ctrl->frame_slot_idx].frame_slot.p_buffer
        .p_data;
    uint16_t sdu_byte_idx = 0U;
    uint16_t length_sdu   = 0U;
    uint16_t remain_byte  = 0U;

    /* Handle convert for single frame*/
    if (RM_LIN_STACK_SINGLE_FRAME_IDX == message_size)
    {
        /* Get NAD and N_SDU data length */
        length_sdu    = (uint16_t) p_tp_pdu_buff[1U] & RM_LIN_STACK_MASK_DL;
        p_tp_pdu_buff = &p_tp_pdu_buff[2U];

        /* Get N_SDU data */
        (void) memcpy(p_tp_sdu_buff, p_tp_pdu_buff, length_sdu);
        p_tp_sdu_buff = &p_tp_sdu_buff[length_sdu];
        p_tp_pdu_buff = &p_tp_pdu_buff[length_sdu];
    }
    /* Handle convert for multi-frame */
    else
    {
        /* Get NAD and N_SDU data length */
        length_sdu = (uint16_t) ((((uint16_t) p_tp_pdu_buff[1U] & RM_LIN_STACK_FF_DL1) << 8U) |
                                 ((uint16_t) p_tp_pdu_buff[2U] & RM_LIN_STACK_FF_DL2));

        for (uint16_t msg_idx = 0U; msg_idx < message_size; msg_idx++)
        {
            /* Handle first frame */
            if (RM_LIN_STACK_FIRST_FRAME_IDX == msg_idx)
            {
                /* Ignore NAD and PCI */
                p_tp_pdu_buff = &p_tp_pdu_buff[3U];

                /* Get N_SDU data */
                (void) memcpy(p_tp_sdu_buff, p_tp_pdu_buff, RM_LIN_STACK_DL_FF_MAX);
                p_tp_sdu_buff = &p_tp_sdu_buff[RM_LIN_STACK_DL_FF_MAX];
                p_tp_pdu_buff = &p_tp_pdu_buff[RM_LIN_STACK_DL_FF_MAX];

                /* Set current sdu */
                sdu_byte_idx = RM_LIN_STACK_DL_FF_MAX;
            }
            /* Handle last consecutive frame */
            else if ((message_size - 1U) == msg_idx)
            {
                /* Calculation remain bytes and ignore NAD, PCI */
                remain_byte   = length_sdu - sdu_byte_idx;
                p_tp_pdu_buff = &p_tp_pdu_buff[2U];

                /* Get N_SDU data */
                (void) memcpy(p_tp_sdu_buff, p_tp_pdu_buff, remain_byte);
                p_tp_sdu_buff = &p_tp_sdu_buff[remain_byte];
                p_tp_pdu_buff = &p_tp_pdu_buff[remain_byte];
                sdu_byte_idx += remain_byte;
            }
            /* Handle consecutive frame */
            else
            {
                /* Ignore NAD and PCI */
                p_tp_pdu_buff = &p_tp_pdu_buff[2U];

                /* Get N_SDU data */
                (void) memcpy(p_tp_sdu_buff, p_tp_pdu_buff, RM_LIN_STACK_DL_CF_MAX);
                p_tp_sdu_buff = &p_tp_sdu_buff[RM_LIN_STACK_DL_CF_MAX];
                p_tp_pdu_buff = &p_tp_pdu_buff[RM_LIN_STACK_DL_CF_MAX];
                sdu_byte_idx += RM_LIN_STACK_DL_CF_MAX;
            }
        }
    }

    /* Clear transport layer data */
    (void) memset(p_extend->tp_buffer.tp_rx_buffer, 0, (size_t) message_size * RM_LIN_STACK_FRAME_STANDARD_SIZE);
}

/*******************************************************************************************************************//**
 * Calculate number of message PDU.
 *
 * @param[in]   dl_sdu        Data length of SDU.
 *
 * @retval  Number of message PDU.
 **********************************************************************************************************************/
__STATIC_INLINE uint16_t rm_lin_stack_calculate_num_msg_pdu (uint16_t dl_sdu)
{
    if (dl_sdu <= RM_LIN_STACK_DL_SF_MAX)
    {
        return 1U;
    }
    else
    {
        return (uint16_t) (1U +
                           ((dl_sdu - RM_LIN_STACK_DL_FF_MAX + RM_LIN_STACK_DL_CF_MAX - 1U) / RM_LIN_STACK_DL_CF_MAX));
    }
}

/*******************************************************************************************************************//**
 * Pack data for Single Frame (SF) then send it out.
 *
 * @param[in]   p_ctrl            Pointer to control block of LIN Stack.
 * @param[in]   p_frame_info      Pointer to frame info.
 *
 * @retval  FSP_SUCCESS          Master/Slave node transmit the frame successfully.
 * @return                       See @ref RENESAS_ERROR_CODES or functions called by this function for other possible
 *                               return codes.
 **********************************************************************************************************************/
__STATIC_INLINE fsp_err_t rm_lin_stack_tp_tx_sf (lin_stack_instance_ctrl_t    * p_ctrl,
                                                 lin_stack_frame_info_t const * p_frame_info)
{
    fsp_err_t             err;
    lin_transfer_params_t lin_transfer_params = p_frame_info->frame_slot;
    uint8_t               buffer[RM_LIN_STACK_FRAME_STANDARD_SIZE] = {0};

    /* Diagnostic Single Frame (SF)
     * _____________________________________________________________
     * |  NAD  |   PCI   |   D1  |  D2  |  D3  |  D4  |  D5  | D6  |
     * |_______|_________|_______|______|______|______|______|_____|
     *   1 byte   1 byte    up to 6 data bytes (total <= 8)
     * Data unused is 0xFF
     *//* Get NAD and PCI for single frame */
    buffer[0] = (LIN_MODE_MASTER == p_ctrl->p_lin->p_cfg->mode) ? p_frame_info->nad : p_ctrl->configured_nad;
    buffer[RM_LIN_STACK_OFFSET_PCI] = (uint8_t) (((uint32_t) lin_transfer_params.num_bytes & RM_LIN_STACK_MASK_DL) |
                                                 ((uint32_t) LIN_STACK_TP_PCI_SF << 4U));

    /* Update data transfer */
    (void) memcpy(&buffer[RM_LIN_STACK_OFFSET_SF_DATA],
                  lin_transfer_params.p_buffer.p_data,
                  lin_transfer_params.num_bytes);

    /* If a PDU is not completely filled with payload data (applies to last CF and SF PDUs only), the publisher
     * of the PDU shall pad the unused bytes with FF16*/
    if (lin_transfer_params.num_bytes < RM_LIN_STACK_DL_SF_MAX)
    {
        uint8_t num_padding_bytes = (uint8_t) (RM_LIN_STACK_DL_SF_MAX - lin_transfer_params.num_bytes);

        /* Update data transfer */
        (void) memset(&buffer[RM_LIN_STACK_OFFSET_SF_DATA + lin_transfer_params.num_bytes],
                      (int32_t) RM_LIN_STACK_PADDING_BYTE,
                      num_padding_bytes);
    }

    lin_transfer_params.num_bytes       = RM_LIN_STACK_FRAME_STANDARD_SIZE;
    lin_transfer_params.p_buffer.p_data = buffer;

    err = p_ctrl->p_lin->p_api->write(p_ctrl->p_lin->p_ctrl, &lin_transfer_params);

    if (FSP_SUCCESS == err)
    {
        /* Update transport layer state */
        p_ctrl->tp_ctrl.remain_tx_bytes = 0U;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Pack data for First Frame (FF) then send it out.
 *
 * @param[in]   p_ctrl            Pointer to control block of LIN Stack.
 * @param[in]   p_frame_info      Pointer to frame info.
 *
 * @retval  FSP_SUCCESS          Master/Slave node transmit the frame successfully.
 * @return                       See @ref RENESAS_ERROR_CODES or functions called by this function for other possible
 *                               return codes.
 **********************************************************************************************************************/
__STATIC_INLINE fsp_err_t rm_lin_stack_tp_tx_ff (lin_stack_instance_ctrl_t    * p_ctrl,
                                                 lin_stack_frame_info_t const * p_frame_info)
{
    fsp_err_t             err;
    lin_transfer_params_t lin_transfer_params = p_frame_info->frame_slot;
    p_ctrl->tp_ctrl.tx_buffer_index = 0U;
    p_ctrl->tp_ctrl.remain_tx_bytes = lin_transfer_params.num_bytes;
    p_ctrl->tp_ctrl.tx_seq_num      = 0U;
    uint8_t buffer[RM_LIN_STACK_FRAME_STANDARD_SIZE] = {0};

    /* Diagnostic First Frame (FF) - start of segmented message
     * _______________________________________________________________
     * |  NAD  |   PCI   |  LEN_L  |  D1  |  D2  |  D3  |  D4  | D5  |
     * |_______|_________|_________|______|______|______|______|_____|
     *   1 byte   1 byte    1 byte   up to 5 data bytes
     *
     * PCI: Bits 7..4 = 0x1 (FF type)
     *      Bits 3..0 = high nibble of total payload length
     * LEN_L: low byte of total payload length
     * D1-D5: first 5 bytes of payload
     *//* Get NAD and PCI for first frame */
    buffer[0] = (LIN_MODE_MASTER == p_ctrl->p_lin->p_cfg->mode) ? p_frame_info->nad : p_ctrl->configured_nad;
    buffer[RM_LIN_STACK_OFFSET_PCI] =
        (uint8_t) ((((uint32_t) lin_transfer_params.num_bytes >> 8U) & RM_LIN_STACK_FF_DL1) |
                   ((uint32_t) LIN_STACK_TP_PCI_FF << 4U));
    buffer[RM_LIN_STACK_OFFSET_FF_DL_LSB] = ((uint8_t) (lin_transfer_params.num_bytes) & RM_LIN_STACK_FF_DL2);

    /* Update data transfer */
    (void) memcpy(&buffer[RM_LIN_STACK_OFFSET_FF_DATA], lin_transfer_params.p_buffer.p_data, RM_LIN_STACK_DL_FF_MAX);

    lin_transfer_params.p_buffer.p_data = buffer;
    lin_transfer_params.num_bytes       = RM_LIN_STACK_FRAME_STANDARD_SIZE;

    err = p_ctrl->p_lin->p_api->write(p_ctrl->p_lin->p_ctrl, &lin_transfer_params);

    if (FSP_SUCCESS == err)
    {
        /* Update transport layer state */
        p_ctrl->tp_ctrl.remain_tx_bytes -= RM_LIN_STACK_DL_FF_MAX;
        p_ctrl->tp_ctrl.tx_buffer_index += RM_LIN_STACK_DL_FF_MAX;
        uint8_t tmp_tx_seq_num = p_ctrl->tp_ctrl.tx_seq_num;
        tmp_tx_seq_num++;
        p_ctrl->tp_ctrl.tx_seq_num = tmp_tx_seq_num;
    }

    return err;
}

/*******************************************************************************************************************//**
 * Pack data for Consecutive Frame (CF) then send it out.
 *
 * @param[in]   p_ctrl            Pointer to control block of LIN Stack.
 * @param[in]   p_frame_info      Pointer to frame info.
 *
 * @retval  FSP_SUCCESS          Master/Slave node transmit the frame successfully.
 * @return                       See @ref RENESAS_ERROR_CODES or functions called by this function for other possible
 *                               return codes.
 **********************************************************************************************************************/
__STATIC_INLINE fsp_err_t rm_lin_stack_tp_tx_cf (lin_stack_instance_ctrl_t    * p_ctrl,
                                                 lin_stack_frame_info_t const * p_frame_info)
{
    fsp_err_t             err;
    lin_transfer_params_t lin_transfer_params = p_frame_info->frame_slot;
    uint8_t               buffer[RM_LIN_STACK_FRAME_STANDARD_SIZE] = {0};

    uint16_t length =
        (p_ctrl->tp_ctrl.remain_tx_bytes >=
         RM_LIN_STACK_DL_CF_MAX) ? RM_LIN_STACK_DL_CF_MAX : p_ctrl->tp_ctrl.remain_tx_bytes;

    /* Diagnostic Consecutive Frame (CF) - continuation of FF
     * _____________________________________________________________
     * |  NAD  |   PCI   |   D1  |  D2  |  D3  |  D4  |  D5  | D6  |
     * |_______|_________|_______|______|______|______|______|_____|
     *   1 byte   1 byte    up to 6 data bytes
     * PCI: high nibble = 0x2 (CF), low nibble = sequence number (0-15)
     *//* Get NAD and PCI for consecutive frame */
    buffer[0] = (LIN_MODE_MASTER == p_ctrl->p_lin->p_cfg->mode) ? p_frame_info->nad : p_ctrl->configured_nad;
    buffer[RM_LIN_STACK_OFFSET_PCI] =
        (uint8_t) ((uint32_t) p_ctrl->tp_ctrl.tx_seq_num | ((uint32_t) LIN_STACK_TP_PCI_CF << 4U));

    /* Update data transfer */
    (void) memcpy(&buffer[RM_LIN_STACK_OFFSET_CF_DATA],
                  &lin_transfer_params.p_buffer.p_data[p_ctrl->tp_ctrl.tx_buffer_index], length);

    /* If a PDU is not completely filled with payload data (applies to last CF and SF PDUs only), the publisher
     * of the PDU shall pad the unused bytes with FF16*/
    if (length < RM_LIN_STACK_DL_CF_MAX)
    {
        uint8_t num_padding_bytes = (uint8_t) (RM_LIN_STACK_FRAME_STANDARD_SIZE -
                                               (lin_transfer_params.num_bytes % RM_LIN_STACK_FRAME_STANDARD_SIZE));

        /* Update data transfer */
        (void) memset(&buffer[RM_LIN_STACK_OFFSET_CF_DATA + lin_transfer_params.num_bytes],
                      (int32_t) RM_LIN_STACK_PADDING_BYTE,
                      num_padding_bytes);
    }

    lin_transfer_params.p_buffer.p_data = buffer;
    lin_transfer_params.num_bytes       = RM_LIN_STACK_FRAME_STANDARD_SIZE;

    err = p_ctrl->p_lin->p_api->write(p_ctrl->p_lin->p_ctrl, &lin_transfer_params);

    if (FSP_SUCCESS == err)
    {
        /* Update sequence number for consecutive frame */
        p_ctrl->tp_ctrl.remain_tx_bytes -= length;
        p_ctrl->tp_ctrl.tx_buffer_index += length;

        p_ctrl->tp_ctrl.tx_seq_num += 1U;
        if (p_ctrl->tp_ctrl.tx_seq_num > RM_LIN_STACK_SEQ_NUMBER_MAX)
        {
            p_ctrl->tp_ctrl.tx_seq_num = 0U;
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * Convert data from N_SDU to N_PDU format for transmit diagnostic frame.
 *
 * @param[in]   p_ctrl            Pointer to control block of LIN Stack.
 * @param[in]   p_frame_info      Pointer to frame info.
 *
 * @retval  FSP_SUCCESS          Master/Slave node transmit the frame successfully.
 * @return                       See @ref RENESAS_ERROR_CODES or functions called by this function for other possible
 *                               return codes.
 **********************************************************************************************************************/
__STATIC_INLINE fsp_err_t rm_lin_stack_tp_tx (lin_stack_instance_ctrl_t    * p_ctrl,
                                              lin_stack_frame_info_t const * p_frame_info)
{
    /* The N_PDU buffer is filled byte by byte in frame order, so the walking pointers below are advanced
     * with pointer arithmetic instead of indexing */

    fsp_err_t err;
    p_ctrl->tp_ctrl.msg_size = p_frame_info->frame_slot.num_bytes;

    /* Handle single frame */
    if (RM_LIN_STACK_DL_SF_MAX >= p_ctrl->tp_ctrl.msg_size)
    {
        err = rm_lin_stack_tp_tx_sf(p_ctrl, p_frame_info);
    }
    /* Handle multi-frame */
    else
    {
        if (LIN_STACK_TP_STATE_IN_PROGRESS == p_ctrl->tp_ctrl.tx_state)
        {
            /* Handle consecutive frame */
            err = rm_lin_stack_tp_tx_cf(p_ctrl, p_frame_info);
        }
        else
        {
            /* Handle first frame*/
            err = rm_lin_stack_tp_tx_ff(p_ctrl, p_frame_info);
        }
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Master/Slave node receive consecutive frame.
 *
 * @param[in]   p_ctrl            Pointer to control block of LIN Stack.
 * @param[in]   p_frame_info      Pointer to frame info.
 *
 * @retval  FSP_SUCCESS          Master/Slave node receive the frame successfully.
 * @return                       See @ref RENESAS_ERROR_CODES or functions called by this function for other
 *                               possible return codes.
 **********************************************************************************************************************/
__STATIC_INLINE fsp_err_t rm_lin_stack_tp_rx_cf (lin_stack_instance_ctrl_t const * p_ctrl,
                                                 lin_stack_frame_info_t const    * p_frame_info)
{
    /* The N_PDU buffer is filled byte by byte in frame order, so the walking pointers below are advanced
     * with pointer arithmetic instead of indexing */

    fsp_err_t err;

    lin_stack_extended_cfg_t const * p_extend            = (lin_stack_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    lin_transfer_params_t            lin_transfer_params = p_frame_info[p_ctrl->frame_slot_idx].frame_slot;

    lin_transfer_params.p_buffer.p_data = &p_extend->tp_buffer.tp_rx_buffer[p_ctrl->tp_ctrl.rx_buffer_index];
    lin_transfer_params.num_bytes       = RM_LIN_STACK_FRAME_STANDARD_SIZE;

    err = p_ctrl->p_lin->p_api->read(p_ctrl->p_lin->p_ctrl, &lin_transfer_params);

    return err;
}

/*******************************************************************************************************************//**
 * @brief Master/Slave node receive a frame.
 *
 * @param[in]   p_ctrl            Pointer to control block of LIN Stack.
 * @param[in]   p_frame_info      Pointer to frame info.
 *
 * @retval  FSP_SUCCESS          Master/Slave node receive the frame successfully.
 * @return                       See @ref RENESAS_ERROR_CODES or functions called by this function for other
 *                               possible return codes.
 **********************************************************************************************************************/
__STATIC_INLINE fsp_err_t rm_lin_stack_tp_rx (lin_stack_instance_ctrl_t    * p_ctrl,
                                              lin_stack_frame_info_t const * p_frame_info)
{
    /* The N_PDU buffer is filled byte by byte in frame order, so the walking pointers below are advanced
     * with pointer arithmetic instead of indexing */

    fsp_err_t err;

    lin_stack_extended_cfg_t const * p_extend            = (lin_stack_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    lin_transfer_params_t            lin_transfer_params = p_frame_info->frame_slot;

    if (LIN_STACK_TP_STATE_IN_PROGRESS != p_ctrl->tp_ctrl.rx_state)
    {
        p_ctrl->tp_ctrl.rx_buffer_index = 0U;
        p_ctrl->tp_ctrl.remain_rx_bytes = lin_transfer_params.num_bytes;
        p_ctrl->tp_ctrl.msg_size        = lin_transfer_params.num_bytes;
        p_ctrl->tp_ctrl.rx_seq_num      = 0U;
    }

    lin_transfer_params.p_buffer.p_data = &p_extend->tp_buffer.tp_rx_buffer[p_ctrl->tp_ctrl.rx_buffer_index];
    lin_transfer_params.num_bytes       = RM_LIN_STACK_FRAME_STANDARD_SIZE;

    err = p_ctrl->p_lin->p_api->read(p_ctrl->p_lin->p_ctrl, &lin_transfer_params);

    if ((FSP_SUCCESS == err) && (LIN_MODE_MASTER == p_ctrl->p_lin->p_cfg->mode))
    {
        p_ctrl->n_as_timeout = 0U;
    }

    return err;
}

/*******************************************************************************************************************//**
 * @brief Convert data from N_SDU to N_PDU format then send the message.
 *
 * The function will convert the message from N_SDU format to N_PDU format.
 * It will handle single frame and multi-frame messages accordingly.
 * It will also handle padding of unused bytes in the last CF and SF PDUs.
 *
 * @param[in] p_ctrl             Pointer to control block of LIN Stack.
 * @param[in] length             The length of the message to be sent.
 * @param[in] nad                The node address of the node will dedicate NAD this request.
 * @param[in] p_data             Data of the message to be sent.
 **********************************************************************************************************************/
static void rm_lin_stack_ldsendmessage (lin_stack_instance_ctrl_t * const p_ctrl, /* PRQA S 1505 # Advisory R-8.7 */
                                        uint16_t                          length,
                                        uint8_t                           nad,
                                        const uint8_t * const             p_data) /* PRQA S 1505 # Advisory R-8.7 */
{
    fsp_err_t err;
    lin_stack_extended_cfg_t const * p_extend =
        (lin_stack_extended_cfg_t const *) p_ctrl->p_cfg->p_extend;               /* PRQA S 0316 # Advisory R-11.5 */

    uint8_t * buffer = p_extend->tp_buffer.tp_tx_buffer;

    /* Diagnostic Single Frame (SF)
     * _____________________________________________________________
     * |  NAD  |   PCI   |   D1  |  D2  |  D3  |  D4  |  D5  | D6  |
     * |_______|_________|_______|______|______|______|______|_____|
     *   1 byte   1 byte    up to 6 data bytes (total <= 8)
     * Data unused is 0xFF
     *//* Get NAD and PCI for single frame */
    *(buffer) = nad;
    buffer[RM_LIN_STACK_OFFSET_PCI] = (uint8_t) (((uint32_t) length & RM_LIN_STACK_MASK_DL) |
                                                 ((uint32_t) LIN_STACK_TP_PCI_SF << 4U));

    /* Update data transfer */
    (void) memcpy(&buffer[RM_LIN_STACK_OFFSET_SF_DATA], p_data, length);

    /* If a PDU is not completely filled with payload data (applies to last CF and SF PDUs only), the publisher
     * of the PDU shall pad the unused bytes with FF16*/
    if (length < RM_LIN_STACK_DL_SF_MAX)
    {
        uint8_t num_padding_bytes = (uint8_t) (RM_LIN_STACK_DL_SF_MAX - length);

        /* Update data transfer */
        (void) memset(&buffer[RM_LIN_STACK_OFFSET_SF_DATA + length],
                      (int32_t) RM_LIN_STACK_PADDING_BYTE,
                      num_padding_bytes);
    }

    if (LIN_MODE_MASTER == p_ctrl->p_lin->p_cfg->mode)
    {
        lin_transfer_params_t lin_transfer_params =
        {
            .id              = RM_LIN_STACK_MRF_ID,
            .p_buffer.p_data = buffer,
            .num_bytes       = RM_LIN_STACK_FRAME_STANDARD_SIZE,
            .checksum_type   = LIN_CHECKSUM_TYPE_CLASSIC,
        };

        err = p_ctrl->p_lin->p_api->write(p_ctrl->p_lin->p_ctrl, &lin_transfer_params);

        if (FSP_SUCCESS == err)
        {
            /* Update transport layer state */
            p_ctrl->tp_ctrl.remain_tx_bytes = 0U;
        }
    }
}

/*******************************************************************************************************************//**
 * LIN transport layer handle transmission N_As timeout.
 *
 * @param[in]   p_ctrl      Pointer to control block of LIN Stack.
 **********************************************************************************************************************/
__STATIC_INLINE void rm_lin_stack_tp_tx_error_handle (lin_stack_instance_ctrl_t const * p_ctrl)
{
    lin_stack_extended_cfg_t const * p_extend = (lin_stack_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* The message transmission shall be aborted by the transmitter after occurrence of an N_As timeout */
    /* Clear tx buffer */
    (void) memset(p_extend->tp_buffer.tp_tx_buffer, 0, p_extend->tp_buffer.tp_tx_size);

    /* Abort communication */
    (void) R_RLIN3_LIN_CommunicationAbort(p_ctrl->p_lin->p_ctrl);
}

/*******************************************************************************************************************//**
 * LIN diagnostic services process when there is a request from master.
 * Slave node only
 *
 * @param[in]   p_ctrl           Pointer to control block of LIN Stack.
 **********************************************************************************************************************/
__STATIC_INLINE void rm_lin_stack_ld_service_handler (lin_stack_instance_ctrl_t * p_ctrl)
{
    lin_stack_extended_cfg_t const * p_extend = (lin_stack_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint16_t        length        = p_ctrl->tp_ctrl.msg_size;
    uint8_t const * p_tp_pdu_buff = p_extend->tp_buffer.tp_rx_buffer;

    /* Process when slave node and single frame*/
    if ((length <= RM_LIN_STACK_FRAME_STANDARD_SIZE) && (p_ctrl->p_lin->p_cfg->mode != LIN_MODE_MASTER))
    {
        /* Get uds service*/
        uint8_t sid = p_tp_pdu_buff[2U];

        switch (sid)
        {
            case (uint8_t) LIN_STACK_LD_SERVICE_ID_ASSIGN_NAD:
            {
                /* Process assign node address */
                rm_lin_stack_ld_assign_nad_handler(p_ctrl);
                break;
            }

            case (uint8_t) LIN_STACK_LD_SERVICE_ID_ASSIGN_FRAME_IDENTIFIER_RANGE:
            {
                /* Process assign frame identifier range */
                rm_lin_stack_ld_assign_frame_identifier_range_handler(p_ctrl);
                break;
            }

            case (uint8_t) LIN_STACK_LD_SERVICE_ID_SAVE_CONFIGURATION:
            {
                rm_lin_stack_ld_save_configuration_handler(p_ctrl);
                break;
            }

            default:
            {
                /* Do nothing */
                break;
            }
        }
    }
}

/*******************************************************************************************************************//**
 * LIN diagnostic services process when there is a request to assign a node address.
 * Slave node only
 *
 * @param[in]   p_ctrl           Pointer to control block of LIN Stack.
 **********************************************************************************************************************/
__STATIC_INLINE void rm_lin_stack_ld_assign_nad_handler (lin_stack_instance_ctrl_t * p_ctrl)
{
    lin_stack_extended_cfg_t const * p_extend = (lin_stack_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint8_t const * p_tp_pdu_buff             = p_extend->tp_buffer.tp_rx_buffer;
    uint8_t         sid = p_tp_pdu_buff[2U];

    /* Get current NAD */
    uint8_t nad = p_tp_pdu_buff[0U];

    /* Get supplier identifier and function identifier */
    uint16_t supplier_id = (uint16_t) (p_tp_pdu_buff[4U] | ((uint16_t) p_tp_pdu_buff[3U] << 8U));
    uint16_t function_id = (uint16_t) (p_tp_pdu_buff[6U] | ((uint16_t) p_tp_pdu_buff[5U] << 8U));

    if (RM_LIN_STACK_NAD_BROADCAST == nad)
    {
        /* Check supplier identifier and function identifier */
        if ((RM_LIN_STACK_SUPPLIER_IDENTIFIER_WILDCARDS == supplier_id) &&
            (RM_LIN_STACK_FUNCTION_IDENTIFIER_WILDCARDS == function_id))
        {
            /* Update NAD */
            p_ctrl->configured_nad = p_tp_pdu_buff[7U];

            /* Send positive response */
            rm_lin_stack_ld_slave_make_response(p_ctrl, LIN_STACK_LD_RESPONSE_POSITIVE,
                                                (lin_stack_ld_service_id_t) sid); /* PRQA S 4342 # Advisory R-10.5 */
        }
        else
        {
            /* Invalid id, this device is not addressed do nothing */
        }
    }
    else
    {
        /* Check supplier identifier and function identifier */
        if ((supplier_id == p_extend->node_config.product_id.supplier_id) &&
            (function_id == p_extend->node_config.product_id.function_id))
        {
            /* Update NAD */
            p_ctrl->configured_nad = p_tp_pdu_buff[7U];

            /* Send positive response */
            rm_lin_stack_ld_slave_make_response(p_ctrl, LIN_STACK_LD_RESPONSE_POSITIVE,
                                                (lin_stack_ld_service_id_t) sid); /* PRQA S 4342 # Advisory R-10.5 */
        }
        else
        {
            /* Invalid id, this device is not addressed do nothing */
        }
    }
}

/*******************************************************************************************************************//**
 * LIN diagnostic services process when there is a request to assign frame identifier range.
 * Slave node only
 *
 * @param[in]   p_ctrl           Pointer to control block of LIN Stack.
 **********************************************************************************************************************/
__STATIC_INLINE void rm_lin_stack_ld_assign_frame_identifier_range_handler (lin_stack_instance_ctrl_t * p_ctrl)
{
    lin_stack_extended_cfg_t const * p_extend = (lin_stack_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint8_t const * p_tp_pdu_buff             = p_extend->tp_buffer.tp_rx_buffer;
    uint8_t       * p_list_pids               = p_ctrl->p_list_pids_ram;
    uint8_t         num_pids  = p_ctrl->num_pids;
    bool            check_err = true;

    /* Get information from Rx transport layer buffer */
    uint8_t pci_length  = p_tp_pdu_buff[1U] & RM_LIN_STACK_MASK_DL;
    uint8_t sid         = p_tp_pdu_buff[2U];
    uint8_t start_frame = p_tp_pdu_buff[3U];

    /* Calculation remain pids*/
    uint8_t remain_pids = num_pids - start_frame;

    if (remain_pids > RM_LIN_STACK_MAX_PID_ASSIGN)
    {
        remain_pids = RM_LIN_STACK_MAX_PID_ASSIGN;
    }

    /* The service shall only be processed by the slave node if the PCI.length matches and the start index is
     * consistent with the amount of PIDs supported in the node */
    if ((start_frame >= num_pids) || (pci_length != 6U))
    {
        check_err = false;
    }
    else
    {
        for (uint8_t i = 0U; i < (RM_LIN_STACK_MAX_PID_ASSIGN - remain_pids); i++)
        {
            if (p_tp_pdu_buff[7U - i] != RM_LIN_STACK_PID_FRAME_IGNORE)
            {
                check_err = false;
            }
        }
    }

    /* Frames with frame identifiers 6010 (3C16) to 6310 (3F16) shall not be changed
     * (diagnostic frames and reserved frames).*/
    for (uint8_t remain_idx = 0U; remain_idx < remain_pids; remain_idx++)
    {
        if ((RM_LIN_STACK_MASTER_REQ_DIAG == p_list_pids[start_frame + remain_idx]) ||
            (RM_LIN_STACK_SLAVE_RES_DIAG == p_list_pids[start_frame + remain_idx]) ||
            (RM_LIN_STACK_ID_RESERVED1 == p_list_pids[start_frame + remain_idx]) ||
            (RM_LIN_STACK_ID_RESERVED2 == p_list_pids[start_frame + remain_idx]))
        {
            if (p_tp_pdu_buff[4U + remain_idx] != RM_LIN_STACK_PID_FRAME_IGNORE)
            {
                check_err = false;
            }
        }
    }

    /* Check frame error */
    if (true == check_err)
    {
        for (uint8_t pid_idx = 0U; pid_idx < RM_LIN_STACK_MAX_PID_ASSIGN; pid_idx++)
        {
            /* Process unassign PID */
            if (RM_LIN_STACK_PID_FRAME_UNASSIGN == p_tp_pdu_buff[4U + pid_idx])
            {
                p_list_pids[start_frame + pid_idx] = RM_LIN_STACK_PID_INVALID_FRAME;
                p_ctrl->p_schedule_tbl[RM_LIN_STACK_SLAVE_SCHEDULE].
                p_frame_info[start_frame + pid_idx].frame_slot.id = RM_LIN_STACK_PID_INVALID_FRAME &
                                                                    LIN_STACK_PRV_ID_MSK;
            }
            /* Process Ignore PID */
            else if (RM_LIN_STACK_PID_FRAME_IGNORE == p_tp_pdu_buff[4U + pid_idx])
            {
                /* Do nothing */
            }
            /* Process Change PID */
            else
            {
                p_list_pids[start_frame +
                            pid_idx] = p_tp_pdu_buff[4U + pid_idx];
                p_ctrl->p_schedule_tbl[RM_LIN_STACK_SLAVE_SCHEDULE].p_frame_info[start_frame +
                                                                                 pid_idx].frame_slot.id =
                    p_tp_pdu_buff[4U + pid_idx] & LIN_STACK_PRV_ID_MSK;
            }
        }

        /* Slave send positive response */
        rm_lin_stack_ld_slave_make_response(p_ctrl, LIN_STACK_LD_RESPONSE_POSITIVE, (lin_stack_ld_service_id_t) sid); /* PRQA S 4342 # Advisory R-10.5 */
    }
}

/*******************************************************************************************************************//**
 * LIN diagnostic services process when there is a request to save configuration.
 * Slave node only
 *
 * @param[in]   p_ctrl           Pointer to control block of LIN Stack.
 **********************************************************************************************************************/
__STATIC_INLINE void rm_lin_stack_ld_save_configuration_handler (lin_stack_instance_ctrl_t * p_ctrl)        /* PRQA S 3673 # Advisory R-8.13 */
{
    /* User custom */
#if defined(LIN_STACK_NODE_CONFIGURATION_ENABLE) && (LIN_STACK_NODE_CONFIGURATION_ENABLE)
    lin_stack_extended_cfg_t const * p_extend = (lin_stack_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint8_t * p_tp_pdu_buff = p_extend->tp_buffer.tp_rx_buffer;
    uint8_t   sid           = p_tp_pdu_buff[2U];
    bool      retval        = false;

    if (NULL != p_ctrl->p_cfg->p_extend)
    {
        lin_stack_extended_cfg_t const * p_callback = p_ctrl->p_cfg->p_extend;

        if (NULL != p_callback->p_node_cfg_handle)
        {
            p_callback->p_node_cfg_handle(p_ctrl);
            retval = true;
        }

        if (true == retval)
        {
            /* Slave send positive response */
            rm_lin_stack_ld_slave_make_response(p_ctrl, LIN_STACK_LD_RESPONSE_POSITIVE, sid);
        }
    }

#else
    FSP_PARAMETER_NOT_USED(p_ctrl);
#endif
}

/*******************************************************************************************************************//**
 * LIN diagnostic services process, when completed handles diagnostic services
 * Slave node only
 *
 * @param[in]   p_ctrl           Pointer to control block of LIN Stack.
 * @param[in]   resp_type        Type of response for diagnostic service.
 * @param[in]   sid              Service Identifier.
 **********************************************************************************************************************/
static void rm_lin_stack_ld_slave_make_response (lin_stack_instance_ctrl_t * p_ctrl,
                                                 lin_stack_ld_response_t     resp_type,
                                                 lin_stack_ld_service_id_t   sid)
{
    /* Check response type */
    if (LIN_STACK_LD_RESPONSE_POSITIVE == resp_type)
    {
        /* Get Node address */
        uint8_t nad    = p_ctrl->configured_nad;
        uint8_t buffer = 0U;
        p_ctrl->tp_ctrl.positive_response = true;

        switch (sid)
        {
            case LIN_STACK_LD_SERVICE_ID_ASSIGN_NAD:
            {
                /* Make Positive response for service identifier*/
                buffer = (uint8_t) ((uint32_t) LIN_STACK_LD_SERVICE_ID_ASSIGN_NAD +
                                    RM_LIN_STACK_DEV_POSITIVE_RESPONSE);
                break;
            }

            case LIN_STACK_LD_SERVICE_ID_ASSIGN_FRAME_IDENTIFIER_RANGE:
            {
                /* Make Positive response for service identifier*/
                buffer = (uint8_t) ((uint32_t) LIN_STACK_LD_SERVICE_ID_ASSIGN_FRAME_IDENTIFIER_RANGE +
                                    RM_LIN_STACK_DEV_POSITIVE_RESPONSE);
                break;
            }

            case LIN_STACK_LD_SERVICE_ID_SAVE_CONFIGURATION:
            {
                /* Make Positive response for service identifier*/
                buffer = (uint8_t) ((uint32_t) LIN_STACK_LD_SERVICE_ID_SAVE_CONFIGURATION +
                                    RM_LIN_STACK_DEV_POSITIVE_RESPONSE);
                break;
            }

            default:
            {
                /*  Do nothing */
                break;
            }
        }

        /* Request send positive response */
        rm_lin_stack_ldsendmessage(p_ctrl, 1U, nad, &buffer);
    }
    else
    {
        /* Negative response do nothing */
    }
}

/*******************************************************************************************************************//**
 * Interrupt service routines
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * LIN Stack interrupt processing According to  LIN driver. LIN interrupt fires when occurs the following case
 * Successful header transmission or reception
 * Successful frame transmission or reception
 * An error that is detected by the RLIN hardware
 *
 * @param[in]     p_args                 Pointer to arguments on stack
 **********************************************************************************************************************/
void rm_lin_stack_lin_callback (lin_callback_args_t * p_args)                                               /* PRQA S 1505, 3673 # Advisory R-8.7 , Advisory R-8.13 */
{
    fsp_err_t err = FSP_SUCCESS;
    lin_stack_instance_ctrl_t      * p_ctrl   = (lin_stack_instance_ctrl_t *) p_args->p_context;            /* PRQA S 0316 # Advisory R-11.5 */
    lin_stack_extended_cfg_t const * p_extend = (lin_stack_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    /* Store callback arguments in memory provided by user if available */
    lin_stack_callback_args_t args = {0U};
    args.channel        = p_args->channel;
    args.bytes_received = p_args->bytes_received;
    args.pid            = p_args->pid;
    args.checksum       = p_args->checksum;
    args.p_context      = p_ctrl->p_context;

    /*  Clear event */
    args.event = LIN_STACK_EVENT_NONE;

    /* RX receive header complete */
    if (LIN_EVENT_RX_HEADER_COMPLETE == p_args->event)
    {
        /* Slave auto read/write*/
        rm_lin_stack_handle_rx_header(p_ctrl, &args);
        p_ctrl->read_inuse++;
    }
    /* TX send data complete */
    else if (LIN_EVENT_TX_DATA_COMPLETE == p_args->event)
    {
        rm_lin_stack_handle_tx_frame(p_ctrl, &args);
    }
    /* RX receive data complete */
    else if (LIN_EVENT_RX_DATA_COMPLETE == p_args->event)
    {
        rm_lin_stack_handle_rx_frame(p_ctrl, &args);
    }
    /* Error handling */
    else if ((LIN_EVENT_ERR_INVALID_CHECKSUM == p_args->event) || (LIN_EVENT_ERR_RESPONSE_PREPARE == p_args->event) ||
             (LIN_EVENT_ERR_FRAMING == p_args->event) || (LIN_EVENT_ERR_BUS_COLLISION_DETECTED == p_args->event) ||
             (LIN_EVENT_ERR_TIMEOUT == p_args->event) || (LIN_EVENT_ERR_PHYSICAL_BUS == p_args->event) ||
             (LIN_EVENT_ERR_SYNC == p_args->event) ||
             (LIN_EVENT_ERR_PARITY == p_args->event))
    {
        /* Set event */
        args.event = LIN_STACK_EVENT_ERR;
    }
    /* Wake-up signal transmission/reception complete */
    else if ((LIN_EVENT_TX_WAKEUP_COMPLETE == p_args->event) ||
             (LIN_EVENT_RX_WAKEUP_COMPLETE == p_args->event))
    {
        err = R_RLIN3_LIN_ModeSwitch(p_extend->p_lin->p_ctrl, RLIN3_LIN_MODE_OPERATION);

        if (FSP_SUCCESS == err)
        {
            /* Set event */
            args.event = LIN_STACK_EVENT_WAKEUP_COMPLETE;
        }
    }
    else
    {
        /* Do nothing */
    }

    /* Check event and Call callback */
    if (args.event != LIN_STACK_EVENT_NONE)
    {
        /* Call user callback */
        rm_lin_stack_call_callback(p_ctrl, &args);
    }
}

/*******************************************************************************************************************//**
 * Slave auto read/write according to configured schedule frame.
 * This function is used in slave mode to read or write frames according to the configured schedule table.
 * The function is called by the slave task and uses the protected ID from the callback argument.
 * It finds the matching frame ID in the schedule table and calls rm_lin_stack_frame_receive or rm_lin_stack_frame_transmit accordingly.
 *
 * @param[in]     p_ctrl        LIN Stack control
 * @param[in]     p_args        Pointer to arguments on stack
 **********************************************************************************************************************/
static void rm_lin_stack_handle_rx_header (lin_stack_instance_ctrl_t * p_ctrl, lin_stack_callback_args_t const * p_args)
{
    uint8_t frame_id = p_args->pid & LIN_STACK_PRV_ID_MSK;

    if (frame_id > RM_LIN_STACK_MAX_ID)
    {
        return;
    }

    lin_stack_extended_cfg_t const * p_extend =
        (lin_stack_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    lin_stack_schedule_table_t const * p_schedule = p_ctrl->p_schedule_tbl;

    for (uint8_t frame_idx = 0U; frame_idx < p_schedule->num_frames; frame_idx++)
    {
        lin_stack_frame_info_t const * p_frame = &p_schedule->p_frame_info[frame_idx];

        if ((frame_id == RM_LIN_STACK_SRF_ID) && p_ctrl->tp_ctrl.positive_response)
        {
            lin_transfer_params_t lin_transfer_params =
            {
                .id              = 0U,
                .p_buffer.p_data = p_extend->tp_buffer.tp_tx_buffer,
                .num_bytes       = RM_LIN_STACK_FRAME_STANDARD_SIZE,
                .checksum_type   = LIN_CHECKSUM_TYPE_CLASSIC,
            };

            (void) p_ctrl->p_lin->p_api->write(p_ctrl->p_lin->p_ctrl, &lin_transfer_params);
        }
        else if (frame_id == p_frame->frame_slot.id)
        {
            p_ctrl->frame_slot_idx = frame_idx;

            if (LIN_STACK_FRAME_DIR_PUB == p_frame->frame_dir)
            {
                (void) rm_lin_stack_frame_transmit(p_ctrl, &p_schedule[p_ctrl->current_schedule_handle], frame_idx);
            }
            else
            {
                (void) rm_lin_stack_frame_receive(p_ctrl, &p_schedule[p_ctrl->current_schedule_handle], frame_idx);
            }

            return;
        }
        else
        {
            /* Do nothing */
        }
    }

    if (RM_LIN_STACK_PID_SLEEP_FRAME == frame_id)
    {
        p_ctrl->p_schedule_tbl   = p_extend->p_sleep_schedule_tbl;
        p_ctrl->num_schedule_tbl = 1U;

        (void) rm_lin_stack_frame_receive(p_ctrl, p_extend->p_sleep_schedule_tbl, 1U);
    }
}

/*******************************************************************************************************************//**
 * Handle LIN RX data complete events
 *
 * @param[in]      p_ctrl        Pointer to control block of LIN Stack.
 * @param[in,out]  p_args        Pointer to arguments on stack
 **********************************************************************************************************************/
__STATIC_INLINE void rm_lin_stack_handle_rx_frame (lin_stack_instance_ctrl_t * const p_ctrl,
                                                   lin_stack_callback_args_t       * p_args)
{
    /* Get latest schedule */
    fsp_err_t err;
    lin_stack_schedule_table_t const * p_schedule =
        &p_ctrl->p_schedule_tbl[p_ctrl->current_schedule_handle];
    lin_stack_extended_cfg_t const * p_extend = (lin_stack_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */

    bool sleep_mode = false;

    if (RM_LIN_STACK_PID_SLEEP_FRAME == p_args->pid)
    {
        sleep_mode =
            (0U == p_extend->p_sleep_schedule_tbl->p_frame_info[1].frame_slot.p_buffer.p_data[0]);
        if (sleep_mode)
        {
            (void) memset(p_extend->p_sleep_schedule_tbl->p_frame_info[1].frame_slot.p_buffer.p_data, 0xFF, 1U);

            err = R_RLIN3_LIN_ModeSwitch(p_ctrl->p_lin->p_ctrl, RLIN3_LIN_MODE_WAKEUP);

            if (FSP_SUCCESS == err)
            {
                /* Set event */
                p_args->event = LIN_STACK_EVENT_SLEEP_COMPLETE;

                return;
            }
        }
    }

    /* Handle transport diagnostic frame */
    if (LIN_STACK_FRAME_DIAG == p_schedule->p_frame_info[p_ctrl->frame_slot_idx].frame_type)
    {
        p_ctrl->st_min = 0U;

        /* Check transport layer error and handle */
        p_args->event = rm_lin_stack_tp_check_rx_frame(p_ctrl, p_args->pid);

        if (LIN_STACK_EVENT_NONE != p_args->event)
        {
            return;
        }

        /* Handle reception interrupt for transport diagnostic frames */
        if ((p_ctrl->tp_ctrl.remain_rx_bytes == 0U) && (LIN_STACK_TP_STATE_IN_PROGRESS == p_ctrl->tp_ctrl.rx_state))
        {
            p_ctrl->n_cr_timeout_start = false;

            rm_lin_stack_ld_service_handler(p_ctrl);

            /*Convert N_PDU to N_SDU format */
            rm_lin_stack_tp_unpack_pdu(p_ctrl);

            /* Set event */
            p_args->event = LIN_STACK_EVENT_FRAME_DIAG_RX_COMPLETE;

            /* Update transport layer state */
            p_ctrl->tp_ctrl.rx_state = LIN_STACK_TP_STATE_IDLE;

            /* Send command reset to timer driver */
            p_ctrl->n_cr_timeout = 0U;
        }
        /* Stop timer when wrong sequence number and N_Cr timeout (abort communication) */
        else if ((LIN_STACK_TP_STATE_SN_WRONG == p_ctrl->tp_ctrl.rx_state) ||
                 (LIN_STACK_TP_STATE_N_CR_TIMEOUT == p_ctrl->tp_ctrl.rx_state))
        {
            p_ctrl->n_cr_timeout_start = false;
        }
        else
        {
            /* Start measurement N_Cr timeout */
            if ((p_ctrl->tp_ctrl.msg_size - p_ctrl->tp_ctrl.remain_rx_bytes) == RM_LIN_STACK_DL_FF_MAX)
            {
                p_ctrl->n_cr_timeout_start = true;
            }
            /* Reset measurement N_Cr timeout */
            else
            {
                /* Send command reset to timer driver */
                p_ctrl->n_cr_timeout = 0U;
            }
        }
    }
    else
    {
        /* Set event */
        p_args->event = LIN_STACK_EVENT_FRAME_RX_COMPLETE;
    }
}

/*******************************************************************************************************************//**
 * Handle LIN TX data complete events
 *
 * @param[in]      p_ctrl        Pointer to control block of LIN Stack.
 * @param[in,out]  p_args        Pointer to arguments on stack
 **********************************************************************************************************************/
__STATIC_INLINE void rm_lin_stack_handle_tx_frame (lin_stack_instance_ctrl_t * const p_ctrl,
                                                   lin_stack_callback_args_t       * p_args)
{
    /* Get latest schedule */
    fsp_err_t err;
    lin_stack_schedule_table_t const * p_schedule =
        &p_ctrl->p_schedule_tbl[p_ctrl->current_schedule_handle];
    bool sleep_mode;

    if (RM_LIN_STACK_PID_SLEEP_FRAME == p_args->pid)
    {
        sleep_mode =
            (0U == p_schedule->p_frame_info[p_ctrl->frame_slot_idx].frame_slot.p_buffer.p_data[0]);
        if (sleep_mode)
        {
            err = R_RLIN3_LIN_ModeSwitch(p_ctrl->p_lin->p_ctrl, RLIN3_LIN_MODE_WAKEUP);

            if (FSP_SUCCESS == err)
            {
                /* Set event */
                p_args->event           = LIN_STACK_EVENT_SLEEP_COMPLETE;
                p_ctrl->schedule_active = false;

                return;
            }
        }
    }

    /* Handle transport diagnostic frame */
    if (LIN_STACK_FRAME_DIAG == p_schedule->p_frame_info[p_ctrl->frame_slot_idx].frame_type)
    {
        /* abort communication when transport layer is N_As timeout */
        if (p_ctrl->n_as_timeout >= RM_LIN_STACK_N_CR_AS_TIMER_MAX)
        {
            rm_lin_stack_tp_tx_error_handle(p_ctrl);
            p_ctrl->tp_ctrl.tx_state = LIN_STACK_TP_STATE_N_AS_TIMEOUT;
        }
        else
        {
            /* Update transport layer state */
            p_ctrl->tp_ctrl.tx_state = LIN_STACK_TP_STATE_IN_PROGRESS;

            /* Reset separator timeout counter */
            p_ctrl->st_min = 0U;

            /* Handle transmission interrupt for transport diagnostic frames */
            if (p_ctrl->tp_ctrl.remain_tx_bytes == 0U)
            {
                /* Set event*/
                p_args->event = LIN_STACK_EVENT_FRAME_DIAG_TX_COMPLETE;

                /* Update transport layer state */
                p_ctrl->tp_ctrl.tx_state = LIN_STACK_TP_STATE_IDLE;
            }
        }

        /* Reset N_AS timeout */
        p_ctrl->n_as_timeout = 0U;
    }
    else
    {
        /* Set event */
        p_args->event = LIN_STACK_EVENT_FRAME_TX_COMPLETE;
    }
}

/*******************************************************************************************************************//**
 * LIN transport layer check and handle when reception new frame.
 *
 * @param[in]   p_ctrl            Pointer to control block of LIN Stack.
 * @param[in]   pid               Protected identifier
 **********************************************************************************************************************/
static lin_stack_event_t rm_lin_stack_tp_check_rx_frame (lin_stack_instance_ctrl_t * p_ctrl, uint8_t pid)
{
    fsp_err_t err;
    lin_stack_extended_cfg_t const * p_extend = (lin_stack_extended_cfg_t const *) p_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Advisory R-11.5 */
    uint8_t const * p_data   = p_extend->tp_buffer.tp_rx_buffer;
    uint16_t        buff_idx = p_ctrl->tp_ctrl.rx_buffer_index;
    uint16_t        length_sdu;
    uint8_t         dl_frame;
    uint8_t         current_nad;

    /* Get current frame type, message state and  transport layer state */
    lin_stack_tp_pci_t       frame_type = (lin_stack_tp_pci_t) ((uint8_t) (p_data[buff_idx + 1U] >> 4U)); /* PRQA S 4342 # Advisory R-10.5 */
    lin_stack_tp_msg_state_t msg_state  = LIN_STACK_TP_MSG_STATE_RX_PASS;

    /* Get current NAD */
    current_nad = p_data[buff_idx] & RM_LIN_STACK_NAD_MASK;

    if ((RM_LIN_STACK_PID_SLEEP_FRAME == pid) && (0U == p_data[0]))
    {
        err = R_RLIN3_LIN_ModeSwitch(p_ctrl->p_lin->p_ctrl, RLIN3_LIN_MODE_WAKEUP);

        if (FSP_SUCCESS == err)
        {
            return LIN_STACK_EVENT_SLEEP_COMPLETE;
        }
    }

    /* Reception of the new message shall only be started if the NAD equals the NAD that was addressed
     * in the appropriate request */
    if ((p_ctrl->p_lin->p_cfg->mode != LIN_MODE_MASTER) && (p_ctrl->configured_nad != current_nad) &&
        (RM_LIN_STACK_NAD_BROADCAST != current_nad))
    {
        msg_state = LIN_STACK_TP_MSG_STATE_RX_IGNORE;
    }

    /* PDUs with unexpected N_PCI types from any node shall be ignored except SingleFrame (SF)
     * and FirstFrame PDUs (FF) */
    if ((frame_type != LIN_STACK_TP_PCI_SF) && ((frame_type != LIN_STACK_TP_PCI_FF) &&
                                                (frame_type != LIN_STACK_TP_PCI_CF)))
    {
        msg_state = LIN_STACK_TP_MSG_STATE_RX_IGNORE;
    }

    /* Receiver handle single frame */
    if (LIN_STACK_TP_PCI_SF == frame_type)
    {
        dl_frame   = RM_LIN_STACK_DL_SF_MAX;
        length_sdu = (uint16_t) p_data[1U] & RM_LIN_STACK_MASK_DL;

        /* A SingleFrame PDU (SF) with a DataLength (DL) value greater than six bytes shall be ignored by the receiver
         * If the network layer receives a SF with a SF_DL equal to zero then the network layer shall ignore the received
         * SF N_PDU*/
        if ((RM_LIN_STACK_INVALID_LENGTH_SDU == length_sdu) || (length_sdu > 6U))
        {
            msg_state = LIN_STACK_TP_MSG_STATE_RX_IGNORE;
        }

        /* When a SingleFrame (SF) or FirstFrame (FF) PDU is received in a slave node, with a NAD not equal
         * to the functional NAD, while a message reception (request) or transmission (response) is already
         * ongoing the current reception or transmission shall be aborted. Reception of the new message shall
         * be started if the NAD equals the node's configured NAD or broadcast NAD */
        if ((p_ctrl->p_lin->p_cfg->mode != LIN_MODE_MASTER) && (current_nad != RM_LIN_STACK_NAD_FUNCTION))
        {
            if (LIN_STACK_TP_STATE_IN_PROGRESS == p_ctrl->tp_ctrl.rx_state)
            {
                msg_state = LIN_STACK_TP_MSG_STATE_RX_ABORT;
            }
            else if (LIN_STACK_TP_STATE_IN_PROGRESS == p_ctrl->tp_ctrl.tx_state)
            {
                msg_state = LIN_STACK_TP_MSG_STATE_TX_ABORT;
            }
            else
            {
                /* Do nothing */
            }
        }

        /* When a SingleFrame (SF) or FirstFrame (FF) PDU is received in a master node while a message
         *  reception (response) is already ongoing the current reception shall be aborted */
        if ((LIN_MODE_MASTER == p_ctrl->p_lin->p_cfg->mode) &&
            (LIN_STACK_TP_STATE_IN_PROGRESS == p_ctrl->tp_ctrl.rx_state))
        {
            msg_state = LIN_STACK_TP_MSG_STATE_RX_ABORT;
        }
    }
    /* Receiver handle first frame */
    else if (LIN_STACK_TP_PCI_FF == frame_type)
    {
        dl_frame   = RM_LIN_STACK_DL_FF_MAX;
        length_sdu = (uint16_t) ((((uint16_t) p_data[1U] & RM_LIN_STACK_FF_DL1) << 8U) |
                                 ((uint16_t) p_data[2U] & RM_LIN_STACK_FF_DL2));

        /* A FirstFrame PDU (FF) with a DataLength (DL) value less than seven bytes shall be ignored by the receiver */

        /* A FirstFrame PDU (FF) with a DataLength (DL) value greater than the maximum available receive
         * buffer size of the slave node shall be ignored by the receiver and the receiver shall not start the
         * reception of a segmented message. This implies of course that the receiving node is receiving the
         * complete message (the target node) and not a fragmented (in case of gateway) */
        if ((length_sdu < 7U) || (length_sdu > p_extend->tp_buffer.tp_rx_size))
        {
            msg_state = LIN_STACK_TP_MSG_STATE_RX_IGNORE;
        }

        /* When a SingleFrame (SF) or FirstFrame (FF) PDU is received in a master node while a message
         *  reception (response) is already ongoing the current reception shall be aborted. */
        if ((LIN_MODE_MASTER == p_ctrl->p_lin->p_cfg->mode) &&
            (LIN_STACK_TP_STATE_IN_PROGRESS == p_ctrl->tp_ctrl.rx_state))
        {
            msg_state = LIN_STACK_TP_MSG_STATE_RX_ABORT;
        }

        /* When a SingleFrame (SF) or FirstFrame (FF) PDU is received in a slave node, with a NAD not equal
         * to the functional NAD, while a message reception (request) or transmission (response) is already
         * ongoing the current reception or transmission shall be aborted. Reception of the new message shall
         * be started if the NAD equals the node's configured NAD or broadcast NAD */
        if ((p_ctrl->p_lin->p_cfg->mode != LIN_MODE_MASTER) && (current_nad != RM_LIN_STACK_NAD_FUNCTION))
        {
            if (LIN_STACK_TP_STATE_IN_PROGRESS == p_ctrl->tp_ctrl.rx_state)
            {
                msg_state = LIN_STACK_TP_MSG_STATE_RX_ABORT;
            }
            else if (LIN_STACK_TP_STATE_IN_PROGRESS == p_ctrl->tp_ctrl.tx_state)
            {
                msg_state = LIN_STACK_TP_MSG_STATE_TX_ABORT;
            }
            else
            {
                /* Do nothing */
            }
        }
    }
    /* If a CF N_PDU message is received with a SequenceNumber (SN) not according to the definition,
     * the message reception shall be aborted */
    else if (LIN_STACK_TP_PCI_CF == frame_type)
    {
        dl_frame = RM_LIN_STACK_DL_CF_MAX;

        uint8_t seq_number = p_data[p_ctrl->tp_ctrl.rx_buffer_index + 1U] &
                             RM_LIN_STACK_SEQ_NUMBER_MAX;
        if (p_ctrl->tp_ctrl.rx_seq_num != seq_number)
        {
            p_ctrl->tp_ctrl.rx_state = LIN_STACK_TP_STATE_SN_WRONG;
            msg_state                = LIN_STACK_TP_MSG_STATE_RX_ABORT;
        }
    }
    else
    {
        /* Do nothing */
    }

    if (p_ctrl->n_cr_timeout >= RM_LIN_STACK_N_CR_AS_TIMER_MAX)
    {
        p_ctrl->tp_ctrl.rx_state = LIN_STACK_TP_STATE_N_CR_TIMEOUT;
    }

    /* Receive transport frame without error */
    if ((LIN_STACK_TP_MSG_STATE_RX_PASS == msg_state) &&
        (p_ctrl->tp_ctrl.rx_state != LIN_STACK_TP_STATE_N_CR_TIMEOUT))
    {
        /* Set transport layer state */
        p_ctrl->tp_ctrl.rx_state = LIN_STACK_TP_STATE_IN_PROGRESS;

        uint16_t const remain_rx_bytes = p_ctrl->tp_ctrl.remain_rx_bytes;
        p_ctrl->tp_ctrl.remain_rx_bytes =
            (uint16_t) (remain_rx_bytes - ((remain_rx_bytes >= dl_frame) ? dl_frame : remain_rx_bytes));
        p_ctrl->tp_ctrl.rx_buffer_index += RM_LIN_STACK_FRAME_STANDARD_SIZE;

        /* Update current sequence number */
        p_ctrl->tp_ctrl.rx_seq_num += 1U;

        if (p_ctrl->tp_ctrl.rx_seq_num > RM_LIN_STACK_SEQ_NUMBER_MAX)
        {
            p_ctrl->tp_ctrl.rx_seq_num = 0U;
        }
    }
    /* Abort communication with wrong sequence number and N_Cr timeout */
    /* The message reception shall be aborted by the receiver after occurrence of an N_Crmax timeout */
    else if ((LIN_STACK_TP_STATE_SN_WRONG == p_ctrl->tp_ctrl.rx_state) ||
             (LIN_STACK_TP_STATE_N_CR_TIMEOUT == p_ctrl->tp_ctrl.rx_state))
    {
        if (LIN_STACK_TP_STATE_SN_WRONG == p_ctrl->tp_ctrl.rx_state)
        {
            /* Set transport layer state */
            p_ctrl->tp_ctrl.rx_state = LIN_STACK_TP_STATE_SN_WRONG;
        }
        else
        {
            /* Set transport layer state */
            p_ctrl->tp_ctrl.rx_state = LIN_STACK_TP_STATE_N_CR_TIMEOUT;
        }

        /* Clear rx buffer */
        (void) memset(p_extend->tp_buffer.tp_rx_buffer, 0, p_extend->tp_buffer.tp_rx_size);

        /* Abort communication */
        (void) R_RLIN3_LIN_CommunicationAbort(p_ctrl->p_lin->p_ctrl);
    }
    /* abort current receive process and receive new data (exception wrong sequence number) */
    else if ((LIN_STACK_TP_MSG_STATE_RX_ABORT == msg_state) || (LIN_STACK_TP_MSG_STATE_TX_ABORT == msg_state))
    {
        /* Clear rx pdu buffer and reset related parameters */
        (void) memset(p_extend->tp_buffer.tp_rx_buffer, 0, p_extend->tp_buffer.tp_rx_size);
        p_ctrl->tp_ctrl.rx_buffer_index = 1U;
        p_ctrl->tp_ctrl.rx_seq_num      = 0U;

        /* Set transport layer state */
        p_ctrl->tp_ctrl.rx_state = LIN_STACK_TP_STATE_FAILED;
    }
    /* Ignore message case */
    else
    {
        /* Set transport layer state */
        p_ctrl->tp_ctrl.rx_state = LIN_STACK_TP_STATE_FAILED;
    }

    return LIN_STACK_EVENT_NONE;
}
