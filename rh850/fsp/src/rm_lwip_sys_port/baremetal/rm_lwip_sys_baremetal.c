/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes   <System Includes> , "Project Includes"
 ***********************************************************************************************************************/
#include "lwip/memp.h"                 /* PRQA S 0380 # DP_MSR_D-1.1-C99_UC1 & DP_MSR_D-1.1-C11_UC1 */
#include "lwip/pbuf.h"
#include "lwip/sys.h"
#include "lwip/timeouts.h"
#include "netif/ppp/ppp_opts.h"

#include "rm_lwip_sys_baremetal.h"
#include "lwip/init.h"
#if (LWIP_VERSION_MAJOR > 2) ||                            \
    (LWIP_VERSION_MAJOR == 2 && LWIP_VERSION_MINOR > 2) || \
    (LWIP_VERSION_MAJOR == 2 && LWIP_VERSION_MINOR == 2 && LWIP_VERSION_REVISION >= 2)
 #define RM_LWIP_SYS_CHECK_TIMEOUTS_RETURNS_TIME    (1)
#else
 #define RM_LWIP_SYS_CHECK_TIMEOUTS_RETURNS_TIME    (0)
#endif

/***********************************************************************************************************************
 * Macro definitions
 ***********************************************************************************************************************/
#if LWIP_DEBUG_TIMERNAMES
 #define HANDLER(x)    x, #x
#else                                                                                                  /* LWIP_DEBUG_TIMERNAMES */
 #define HANDLER(x)    x                                                                               /* PRQA S 1534 # Advisory R-2.5 */
#endif /* LWIP_DEBUG_TIMERNAMES */

#define LWIP_MAX_TIMEOUT    0x7FFFFFFF
#define FSP_ERROR_UNUSED                                                                               /* PRQA S 1534 # Advisory R-2.5 */

/* Check if timer's expiry time is greater than time and care about u32_t wraparounds */
#define TIME_LESS_THAN(t, compare_to)    ((((u32_t) ((t) - (compare_to))) > LWIP_MAX_TIMEOUT) ? 1 : 0) /* PRQA S 3472 # Advisory D-4.9 */

/***********************************************************************************************************************
 * Typedef definitions
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * Exported global variables (to be accessed by other files)
 ***********************************************************************************************************************/

/***********************************************************************************************************************
 * Exported global function
 ***********************************************************************************************************************/
extern rm_lwip_sys_baremetal_instance_t * rm_lwip_sys_baremetal_set_instance(void); /* PRQA S 1753 # DP_MSR_R-8.6_UC1 */
void                                      rm_lwip_sys_baremetal_timer_callback(timer_callback_args_t * p_args);

/***********************************************************************************************************************
 * Private global variables and functions
 ***********************************************************************************************************************/
static void rm_lwip_sys_baremetal_timer_setup(void);

/* Declare memory pool for sys_timeouts. */
LWIP_MEMPOOL_DECLARE(SYS_TIMEOUT, MEMP_NUM_SYS_TIMEOUT, sizeof(struct sys_timeo), "SYS_TIMEOUT") /* PRQA S 1840,3408,3432,4464,1504 # DP_MSR_R-10.4_UC1, DP_MSR_R-8.4_UC1, DP_MSR_R-20.7_UC1, DP_MSR_R-10.3_UC1, Advisory R-8.7 */

static rm_lwip_sys_baremetal_instance_t * gp_lwip_sys_baremetal_instance;                        /* PRQA S 3678 # Advisory R-8.13 */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Function Name             sys_jiffies
 * Description               Return current count in raw.
 ***********************************************************************************************************************/
u32_t sys_jiffies (void)               /* PRQA S 1505 # Advisory R-8.7 */
{
    return gp_lwip_sys_baremetal_instance->p_ctrl->timer_count;
}

/*******************************************************************************************************************//**
 * Function Name             sys_jiffies
 * Description               Return current count in milliseconds. This function is called by lwIP timeouts.
 ***********************************************************************************************************************/
u32_t sys_now (void)                   /* PRQA S 1505 # Advisory R-8.7 */
{
    return sys_jiffies();
}

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * Function Name             sys_timeout_abs
 * Description               Schedule a timeout event to occur at a specific absolute time in the future
 * @param[in] abs_time                                An absolute time
 * @param[in] handler                                A callback function to be called when the timeout expires.
 * @param[in] arg                                A pointer to user data passed into the callback.
 ***********************************************************************************************************************/

/* PRQA S 0292 -- */
static void
#if LWIP_DEBUG_TIMERNAMES
sys_timeout_abs (u32_t abs_time, sys_timeout_handler handler, void * arg, const char * handler_name)
#else                                  /* LWIP_DEBUG_TIMERNAMES */
sys_timeout_abs(u32_t abs_time, sys_timeout_handler handler, void * arg)
#endif
{
    struct sys_timeo * timeout;
    struct sys_timeo * next_timeout_time;

    timeout = (struct sys_timeo *) LWIP_MEMPOOL_ALLOC(SYS_TIMEOUT); /* PRQA S 0316 # Advisory R-11.5 */

    /* Check time out valid */
    if (timeout == NULL)
    {
        /* Report message and return when sys_timeout is NULL */
        LWIP_ASSERT("sys_timeout: timeout != NULL, pool MEMP_SYS_TIMEOUT is empty", timeout != NULL);

        return;
    }

    timeout->next = NULL;
    timeout->h    = handler;
    timeout->arg  = arg;
    timeout->time = abs_time;

#if LWIP_DEBUG_TIMERNAMES
    timeout->handler_name = handler_name;
    LWIP_DEBUGF(TIMERS_DEBUG,
                ("sys_timeout: %p abs_time=%"U32_F " handler=%s arg=%p\n",
                 (void *) timeout, abs_time, handler_name, (void *) arg));
#endif                                 /* LWIP_DEBUG_TIMERNAMES */

    /* Check next time out valid */
    if (gp_lwip_sys_baremetal_instance->p_ctrl->p_next_timeout == NULL)
    {
        /* Return next time out */
        gp_lwip_sys_baremetal_instance->p_ctrl->p_next_timeout = timeout;

        return;
    }

    /* Check if new timeout less than current timeout */
    if (TIME_LESS_THAN(timeout->time, gp_lwip_sys_baremetal_instance->p_ctrl->p_next_timeout->time)) /* PRQA S 1842,3469 # DP_MSR_R-10.4_UC1, Advisory D-4.9 */
    {
        /* Assign new timeout to head timeout */
        timeout->next = gp_lwip_sys_baremetal_instance->p_ctrl->p_next_timeout;
        gp_lwip_sys_baremetal_instance->p_ctrl->p_next_timeout = timeout;
    }
    else
    {
        next_timeout_time = gp_lwip_sys_baremetal_instance->p_ctrl->p_next_timeout;
        while (next_timeout_time != NULL)
        {
            if ((next_timeout_time->next == NULL) || TIME_LESS_THAN(timeout->time, next_timeout_time->next->time)) /* PRQA S 1842,3469,4115,4538 # DP_MSR_R-10.4_UC1, Advisory D-4.9, DP_MSR_R-10.1_UC1, DP_MSR_R-10.1_UC2 */
            {
                /* Tail of timeout list */
                timeout->next           = next_timeout_time->next;
                next_timeout_time->next = timeout;
                break;
            }

            next_timeout_time = next_timeout_time->next;
        }
    }
}

/*******************************************************************************************************************//**
 * Function Name             lwip_cyclic_timer
 * Description               Timer callback function that calls cyclic->handler() and reschedules itself.
 * @param[in] arg                                A pointer to user data passed into the callback.
 ***********************************************************************************************************************/
static
void lwip_cyclic_timer (void * arg)                                                   /* PRQA S 1759 # Advisory R-5.9 */
{
    u32_t now;
    u32_t next_timeout_time;
    const struct lwip_cyclic_timer * cyclic = (const struct lwip_cyclic_timer *) arg; /* PRQA S 0316 # Advisory R-11.5 */

#if LWIP_DEBUG_TIMERNAMES
    LWIP_DEBUGF(TIMERS_DEBUG, ("tcpip: %s()\n", cyclic->handler_name));
#endif
    cyclic->handler();

    /* Get current time */
    now               = sys_now();
    next_timeout_time =
        (u32_t) (gp_lwip_sys_baremetal_instance->p_ctrl->current_timeout_due_time + cyclic->interval_ms); /* overflow handled by TIME_LESS_THAN macro */
    if (TIME_LESS_THAN(next_timeout_time, now))                                                           /* PRQA S 1842,3469 # DP_MSR_R-10.4_UC1, Advisory D-4.9 */
    {
        /* timer would immediately expire again -> "overload" -> restart without any correction */
#if LWIP_DEBUG_TIMERNAMES
        sys_timeout_abs((u32_t) (now + cyclic->interval_ms), lwip_cyclic_timer, arg, cyclic->handler_name);
#else
        sys_timeout_abs((u32_t) (now + cyclic->interval_ms), lwip_cyclic_timer, arg); /* PRQA S 3635 # Advisory R-17.12 */
#endif
    }
    else
    {
        /* correct cyclic interval with handler execution delay and sys_check_timeouts jitter */
#if LWIP_DEBUG_TIMERNAMES
        sys_timeout_abs(next_timeout_time, lwip_cyclic_timer, arg, cyclic->handler_name);
#else
        sys_timeout_abs(next_timeout_time, lwip_cyclic_timer, arg); /* PRQA S 3635 # Advisory R-17.12 */
#endif
    }
}

/*******************************************************************************************************************//**
 * Function Name             sys_timeouts_init
 * Description               Initialize this module
 ***********************************************************************************************************************/
void sys_timeouts_init (void)          /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    int index;                         /* PRQA S 5209 # Advisory D-4.6 */

    /* Initialize memory pool for sys_timeouts. */
    LWIP_MEMPOOL_INIT(SYS_TIMEOUT);

    /* Initialize FSP timer. */
    rm_lwip_sys_baremetal_timer_setup();

    for (index = 0; index < lwip_num_cyclic_timers; index++)
    {
        /* we have to cast via size_t to get rid of const warning
         * (this is OK as cyclic_timer() casts back to const* */
        sys_timeout(lwip_cyclic_timers[index].interval_ms,
                    lwip_cyclic_timer,                                    /* PRQA S 3635 # Advisory R-17.12 */
                    LWIP_CONST_CAST(void *, &lwip_cyclic_timers[index])); /* PRQA S 0326,0329,3432 # DP_MSR_R-11.6_UC1, Advisory R-11.4, DP_MSR_R-20.7_UC1 */
    }
}

/*******************************************************************************************************************//**
 * Function Name             sys_timeout
 * Description               Create a one-shot timer (aka timeout). Timeouts are processed in the
 *                           Following cases:
 *                           - while waiting for a message using sys_timeouts_mbox_fetch()
 *                           - by calling sys_check_timeouts() (NO_SYS==1 only)
 * @param[in] msecs            time in milliseconds after that the timer should expire
 * @param[in] handler        Callback function to call when msecs have elapsed
 * @param[in] arg            Argument to pass to the callback function
 ***********************************************************************************************************************/
#if LWIP_DEBUG_TIMERNAMES
void sys_timeout_debug (u32_t msecs, sys_timeout_handler handler, void * arg, const char * handler_name)
#else                                  /* LWIP_DEBUG_TIMERNAMES */
void sys_timeout (u32_t msecs, sys_timeout_handler handler, void * arg)
#endif /* LWIP_DEBUG_TIMERNAMES */
{
    u32_t next_timeout_time;

    LWIP_ASSERT_CORE_LOCKED();

    LWIP_ASSERT("Timeout time too long, max is LWIP_UINT32_MAX/4 msecs", msecs <= (LWIP_UINT32_MAX / 4U)); /* PRQA S 1840,1281 # DP_MSR_R-10.4_UC1, DP_MSR_R-7.2_UC1 */

    next_timeout_time = (u32_t) (sys_now() + msecs);                                                       /* overflow handled by TIME_LESS_THAN macro */

#if LWIP_DEBUG_TIMERNAMES
    sys_timeout_abs(next_timeout_time, handler, arg, handler_name);
#else
    sys_timeout_abs(next_timeout_time, handler, arg);
#endif
}

/*******************************************************************************************************************//**
 * Function Name             sys_untimeout
 * Description               Go through timeout list (for this task only) and remove the first matching
 *                           entry (subsequent entries remain untouched), even though the timeout has not
 *                           triggered yet.
 * @param[in] handler        Callback function that would be called by the timeout
 * @param[in] arg            Callback argument that would be passed to handler
 ***********************************************************************************************************************/
void sys_untimeout (sys_timeout_handler handler, void * arg) /* PRQA S 3673 # Advisory R-8.13 */
{
    struct sys_timeo * prev_t;
    struct sys_timeo * next_timeout_time;

    LWIP_ASSERT_CORE_LOCKED();

    if (gp_lwip_sys_baremetal_instance->p_ctrl->p_next_timeout == NULL)
    {
        return;
    }

    prev_t            = NULL;
    next_timeout_time = gp_lwip_sys_baremetal_instance->p_ctrl->p_next_timeout;
    while (next_timeout_time != NULL)
    {
        if ((next_timeout_time->h == handler) && (next_timeout_time->arg == arg))
        {
            /* We have a match */
            /* Unlink from previous in list */
            if (prev_t == NULL)
            {
                gp_lwip_sys_baremetal_instance->p_ctrl->p_next_timeout = next_timeout_time->next;
            }
            else
            {
                prev_t->next = next_timeout_time->next;
            }

            /* Remove timeout */
            LWIP_MEMPOOL_FREE(SYS_TIMEOUT, next_timeout_time);

            return;
        }

        prev_t            = next_timeout_time;
        next_timeout_time = next_timeout_time->next;
    }
}

/*******************************************************************************************************************//**
 * Function Name             sys_check_timeouts
 * Description               Handle timeouts for NO_SYS==1 (i.e. without using tcpip_thread/sys_timeouts_mbox_fetch().
 *                           Uses sys_now() to call timeout handler functions when timeouts expire.
 *                           Must be called periodically from your main loop.
 ***********************************************************************************************************************/
#if RM_LWIP_SYS_CHECK_TIMEOUTS_RETURNS_TIME
u32_t sys_check_timeouts (void)        /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
#else
void sys_check_timeouts (void)
#endif
{
    u32_t now;

    LWIP_ASSERT_CORE_LOCKED();

    /* Process only timers expired at the start of the function. */
    now = sys_now();

    do
    {
        struct sys_timeo  * tmptimeout;
        sys_timeout_handler handler;
        void              * arg;

        PBUF_CHECK_FREE_OOSEQ();       /* PRQA S 3344,3469 # DP_MSR_R-14.4_UC1, Advisory D-4.9 */

        tmptimeout = gp_lwip_sys_baremetal_instance->p_ctrl->p_next_timeout;
        if (tmptimeout == NULL)
        {
            /* No timeout pending */
#if RM_LWIP_SYS_CHECK_TIMEOUTS_RETURNS_TIME
            return LWIP_MAX_TIMEOUT;
#else
            return;
#endif
        }

        if (TIME_LESS_THAN(now, tmptimeout->time)) /* PRQA S 1842,3469 # DP_MSR_R-10.4_UC1, Advisory D-4.9 */
        {
            /* Next timeout not due yet: return remaining time in ms */
#if RM_LWIP_SYS_CHECK_TIMEOUTS_RETURNS_TIME
            return (u32_t) (tmptimeout->time - now);
#else
            return;
#endif
        }

        /* Timeout has expired */
        gp_lwip_sys_baremetal_instance->p_ctrl->p_next_timeout = tmptimeout->next;
        handler = tmptimeout->h;
        arg     = tmptimeout->arg;
        gp_lwip_sys_baremetal_instance->p_ctrl->current_timeout_due_time = tmptimeout->time;
#if LWIP_DEBUG_TIMERNAMES
        if (handler != NULL)
        {
            LWIP_DEBUGF(TIMERS_DEBUG,
                        ("sct calling h=%s t=%"U32_F " arg=%p\n",
                         tmptimeout->handler_name, sys_now() - tmptimeout->time, arg));
        }
#endif                                 /* LWIP_DEBUG_TIMERNAMES */
        LWIP_MEMPOOL_FREE(SYS_TIMEOUT, tmptimeout);
        if (handler != NULL)
        {
            handler(arg);
        }

        LWIP_TCPIP_THREAD_ALIVE();

        /* Repeat until all expired timers have been called */
    } while (1);
}

/*******************************************************************************************************************//**
 * Function Name             sys_restart_timeouts
 * Description               Rebase the timeout times to the current time.
 *                           This is necessary if sys_check_timeouts() hasn't been called for a long
 *                           time (e.g. while saving energy) to prevent all timer functions of that period being called.
 ***********************************************************************************************************************/
void sys_restart_timeouts (void)       /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    u32_t              now;
    u32_t              base;
    struct sys_timeo * next_timeout_time;

    if (gp_lwip_sys_baremetal_instance->p_ctrl->p_next_timeout == NULL)
    {
        /* Next timeout invalid */
        return;
    }

    /* Get current time */
    now  = sys_now();
    base = gp_lwip_sys_baremetal_instance->p_ctrl->p_next_timeout->time;

    next_timeout_time = gp_lwip_sys_baremetal_instance->p_ctrl->p_next_timeout;
    while (next_timeout_time != NULL)
    {
        next_timeout_time->time = (next_timeout_time->time - base) + now;
        next_timeout_time       = next_timeout_time->next;
    }
}

/*******************************************************************************************************************//**
 * Function Name             sys_timeouts_sleeptime
 * Description               Return the time left before the next timeout is due. If no timeouts are
 *                           enqueued, returns 0xffffffff
 ***********************************************************************************************************************/
u32_t sys_timeouts_sleeptime (void)    /* PRQA S 1503 # DP_MSR_R-2.1_UC1 */
{
    u32_t now;
    u32_t ret;

    LWIP_ASSERT_CORE_LOCKED();

    if (gp_lwip_sys_baremetal_instance->p_ctrl->p_next_timeout == NULL)
    {
        /* Tail of timeout list */
        return SYS_TIMEOUTS_SLEEPTIME_INFINITE;                                            /* PRQA S 1281 # DP_MSR_R-7.2_UC1 */
    }

    now = sys_now();
    if (TIME_LESS_THAN(gp_lwip_sys_baremetal_instance->p_ctrl->p_next_timeout->time, now)) /* PRQA S 1842,3469 # DP_MSR_R-10.4_UC1, Advisory D-4.9 */
    {
        ret = 0;
    }
    else
    {
        ret = (u32_t) (gp_lwip_sys_baremetal_instance->p_ctrl->p_next_timeout->time - now);
        LWIP_ASSERT("invalid sleeptime", ret <= LWIP_MAX_TIMEOUT); /* PRQA S 1842 # DP_MSR_R-10.4_UC1 */
    }

    return ret;
}

/*******************************************************************************************************************//**
 * Function Name             rm_lwip_sys_baremetal_timer_callback
 * Description               Increments system time.
 * @param[in] p_args         Pointer to callback argument.
 ***********************************************************************************************************************/
void rm_lwip_sys_baremetal_timer_callback (timer_callback_args_t * p_args) /* PRQA S 3673,1505 # Advisory R-8.13, Advisory R-8.7 */
{
    FSP_PARAMETER_NOT_USED(p_args);
    gp_lwip_sys_baremetal_instance->p_ctrl->timer_count += 1;              /* PRQA S 1840 # DP_MSR_R-10.4_UC1 */
}

/*******************************************************************************************************************//**
 * Function Name             rm_lwip_sys_baremetal_timer_setup
 * Description               Initialize and start timers used by the lwIP timeouts features.
 *                           This function is called from sys_timeouts_init.
 ***********************************************************************************************************************/
static void rm_lwip_sys_baremetal_timer_setup (void)
{
    const timer_instance_t * p_timer_instance;

    /* Get instance of baremetal porting layer. */
    gp_lwip_sys_baremetal_instance = rm_lwip_sys_baremetal_set_instance();

    /* Null check for each parameters. */
    if (NULL == gp_lwip_sys_baremetal_instance)
    {
        FSP_ERROR_LOG(FSP_ERROR_UNUSED);

        return;
    }

    if (NULL == gp_lwip_sys_baremetal_instance->p_cfg)
    {
        FSP_ERROR_LOG(FSP_ERROR_UNUSED);

        return;
    }

    if (NULL == gp_lwip_sys_baremetal_instance->p_ctrl)
    {
        FSP_ERROR_LOG(FSP_ERROR_UNUSED);

        return;
    }

    if (NULL == gp_lwip_sys_baremetal_instance->p_cfg->p_timer_instance)
    {
        FSP_ERROR_LOG(FSP_ERROR_UNUSED);

        return;
    }

    /* Initialize control block. */
    gp_lwip_sys_baremetal_instance->p_ctrl->current_timeout_due_time = 0;
    gp_lwip_sys_baremetal_instance->p_ctrl->p_next_timeout           = NULL;
    gp_lwip_sys_baremetal_instance->p_ctrl->timer_count              = 0;

    /* Start timer. */
    p_timer_instance = gp_lwip_sys_baremetal_instance->p_cfg->p_timer_instance;
    p_timer_instance->p_api->open(p_timer_instance->p_ctrl, p_timer_instance->p_cfg);
    p_timer_instance->p_api->callbackSet(p_timer_instance->p_ctrl, rm_lwip_sys_baremetal_timer_callback, NULL, NULL); /* PRQA S 3635 # Advisory R-17.12 */
    p_timer_instance->p_api->start(p_timer_instance->p_ctrl);
}
