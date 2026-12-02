/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "r_clma.h"                    /* PRQA S 0380 */

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/** "CLMA" in ASCII, used to determine if channel is open. */
#define CLMA_OPEN                     (0x434C4D41U) // "CLMA" in ASCII
#define CLMA_WRITE_ACCESS_ENABLE      (0xA5A5A501U) // Enables write access of protected registers
#define CLMA_WRITE_ACCESS_DISABLE     (0xA5A5A500U) // Disables write access of protected registers

/* Tolerance constants */
#define CLMA_TOLERANCE_0_1_PERCENT    (0.001)       // 0.1%
#define CLMA_TOLERANCE_4_5_PERCENT    (0.045)       // 4.5%
#define CLMA_TOLERANCE_5_0_PERCENT    (0.050)       // 5.0%
#define CLMA_TOLERANCE_10_PERCENT     (0.100)       // 10%
#define CLMA_TOLERANCE_NONE           (0.0)         // 0%

/* Divider constants */
#define CLMA_DIV_2                    (2U)
#define CLMA_DIV_4                    (4U)
#define CLMA_DIV_8                    (8U)
#define CLMA_DIV_20                   (20U)
#define CLMA_DIV_32                   (32U)
#define CLMA_DIV_128                  (128U)  /* PRQA S 1534 # Advisory R-2.5 */
#define CLMA_DIV_400                  (400U)
#define CLMA_DIV_1600                 (1600U)
#define CLMA_DIV_6400                 (6400U) /* PRQA S 1534 # Advisory R-2.5 */

/* Minimum limits*/
#define CLMA_SAMPLING_CYCLES          (16U)   /* PRQA S 1534 # Advisory R-2.5 */
#define CLMA_SELFTEST_LIMIT_HIGH      (4U)
#define CLMA_SELFTEST_LIMIT_LOW       (1U)

/* Wait time*/
#define CLMA_SELFTEST_WAIT_TIME       (128U)
#define CLMA_RESET_WAIT_TIME          (32U)

/* CLMA Clock source selectable*/
#define CLMA1_CLOCK_SOURCE_WDTB       (BSP_OPBT_SETTING_OPBT8 & (1UL << 22))
#define CLMA5_CLOCK_SOURCE_UHSB       (BSP_OPBT_SETTING_OPBT8 & (1UL << 23))

/* CLMA Channel not supported Clock Stop Detection Mode*/
#define CLMA_IS_CLOCK_STOP_DECTECTION_SUPPORTED(ch)    !(((ch) == CLMA_CHANNEL_0) || \
                                                         ((ch) == CLMA_CHANNEL_1) || \
                                                         ((ch) == CLMA_CHANNEL_2) || \
                                                         ((ch) == CLMA_CHANNEL_5))

/* CLMA Channel conditions*/
#define CLMA_BIT_MASK_CHANNEL_MOSC     (0x9U)
#define CLMA_BIT_MASK_CHANNEL_HSOSC    (0x17U)

/***********************************************************************************************************************
 * Private function prototypes
 **********************************************************************************************************************/
static void r_clma_limit_calculate(clma_channel_config_t const * channel_config, clma_limits_t * limits);

/***********************************************************************************************************************
 * ISR prototypes
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private global variables
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Global Variables
 **********************************************************************************************************************/

#if ((18U == BSP_FEATURE_CLMA_MAX_CHANNEL))
clma_channel_config_t const g_clma_channel_configs[BSP_FEATURE_CLMA_MAX_CHANNEL] = /* PRQA S 3218, 3408, 1504 # Advisory R-8.9 */
{
    [CLMA_CHANNEL_0] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_4_5_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_HSIOSC_HZ / CLMA_DIV_400,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_MOSC_HZ
    },
    [CLMA_CHANNEL_1] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_4_5_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_MOSC_HZ / CLMA_DIV_32,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_HSIOSC_HZ / CLMA_DIV_20
    },
    [CLMA_CHANNEL_2] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_10_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_4_5_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_HSIOSC_HZ / CLMA_DIV_1600,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_LSIOSC_HZ
    },
    [CLMA_CHANNEL_3] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_MOSC_HZ / CLMA_DIV_32,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_LSB_HZ
    },
    [CLMA_CHANNEL_4] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_HSIOSC_HZ / CLMA_DIV_20,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_LSB_HZ
    },
    [CLMA_CHANNEL_5] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_NONE,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLKC_LSB_HZ / CLMA_DIV_8,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLKC_SBUS_HZ / CLMA_DIV_2
    },
    [CLMA_CHANNEL_6] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLKC_LSB_HZ / CLMA_DIV_8,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_CPU_HZ / CLMA_DIV_4
    },
    [CLMA_CHANNEL_7] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLKC_LSB_HZ / CLMA_DIV_8,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_CPU_HZ / CLMA_DIV_4
    },
    [CLMA_CHANNEL_8] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLKC_LSB_HZ / CLMA_DIV_8,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_CPU_HZ / CLMA_DIV_4
    },
    [CLMA_CHANNEL_9] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLKC_LSB_HZ / CLMA_DIV_8,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_CPU_HZ / CLMA_DIV_4
    },
    [CLMA_CHANNEL_10] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLKC_LSB_HZ / CLMA_DIV_8,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_CPU_HZ / CLMA_DIV_4
    },

    /* CLMA_CHANNEL_11 is not supported - automatically initialized to 0 */
    [CLMA_CHANNEL_12] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLKC_LSB_HZ / CLMA_DIV_8,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_CPU_HZ / CLMA_DIV_4
    },
    [CLMA_CHANNEL_13] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLKC_LSB_HZ / CLMA_DIV_8,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_HBUS_HZ
    },
    [CLMA_CHANNEL_14] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_NONE,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLKC_LSB_HZ / CLMA_DIV_8,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLKC_HSB_HZ
    },
    [CLMA_CHANNEL_15] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_MOSC_HZ / CLMA_DIV_32,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLKC_LSB_HZ
    },
    [CLMA_CHANNEL_16] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLKC_LSB_HZ / CLMA_DIV_8,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_HBUS_HZ
    },
    [CLMA_CHANNEL_17] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_NONE,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLKC_LSB_HZ / CLMA_DIV_8,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLKC_HSB_HZ
    }
};

/* PRQA S 0306 EOF # Advisory R-11.4 */
static R_CLMA0_Type * const gp_clma_reg_base[BSP_FEATURE_CLMA_MAX_CHANNEL] = /* PRQA S 3218 # Advisory R-8.9 */
{
    [CLMA_CHANNEL_0]  = (R_CLMA0_Type *) (uintptr_t) R_CLMA0,
    [CLMA_CHANNEL_1]  = (R_CLMA0_Type *) (uintptr_t) R_CLMA1,
    [CLMA_CHANNEL_2]  = (R_CLMA0_Type *) (uintptr_t) R_CLMA2,
    [CLMA_CHANNEL_3]  = (R_CLMA0_Type *) (uintptr_t) R_CLMA3,
    [CLMA_CHANNEL_4]  = (R_CLMA0_Type *) (uintptr_t) R_CLMA4,
    [CLMA_CHANNEL_5]  = (R_CLMA0_Type *) (uintptr_t) R_CLMA5,
    [CLMA_CHANNEL_6]  = (R_CLMA0_Type *) (uintptr_t) R_CLMA6,
    [CLMA_CHANNEL_7]  = (R_CLMA0_Type *) (uintptr_t) R_CLMA7,
    [CLMA_CHANNEL_8]  = (R_CLMA0_Type *) (uintptr_t) R_CLMA8,
    [CLMA_CHANNEL_9]  = (R_CLMA0_Type *) (uintptr_t) R_CLMA9,
    [CLMA_CHANNEL_10] = (R_CLMA0_Type *) (uintptr_t) R_CLMA10,
    [CLMA_CHANNEL_11] = NULL,          // Not supported
    [CLMA_CHANNEL_12] = (R_CLMA0_Type *) (uintptr_t) R_CLMA12,
    [CLMA_CHANNEL_13] = (R_CLMA0_Type *) (uintptr_t) R_CLMA13,
    [CLMA_CHANNEL_14] = (R_CLMA0_Type *) (uintptr_t) R_CLMA14,
    [CLMA_CHANNEL_15] = (R_CLMA0_Type *) (uintptr_t) R_CLMA15,
    [CLMA_CHANNEL_16] = (R_CLMA0_Type *) (uintptr_t) R_CLMA16,
    [CLMA_CHANNEL_17] = (R_CLMA0_Type *) (uintptr_t) R_CLMA17
};
#elif (16U == BSP_FEATURE_CLMA_MAX_CHANNEL)
clma_channel_config_t const g_clma_channel_configs[BSP_FEATURE_CLMA_MAX_CHANNEL] = /* PRQA S 3218, 3408, 1504 # Advisory R-8.9 */
{
    [CLMA_CHANNEL_0] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_4_5_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_HSIOSC_HZ / CLMA_DIV_400,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_MOSC_HZ
    },
    [CLMA_CHANNEL_1] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_4_5_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_MOSC_HZ / CLMA_DIV_32,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_HSIOSC_HZ / CLMA_DIV_20
    },
    [CLMA_CHANNEL_2] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_10_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_4_5_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_HSIOSC_HZ / CLMA_DIV_1600,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_LSIOSC_HZ
    },
    [CLMA_CHANNEL_3] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_MOSC_HZ / CLMA_DIV_32,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_LSB_HZ
    },
    [CLMA_CHANNEL_4] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_HSIOSC_HZ / CLMA_DIV_20,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_LSB_HZ
    },
    [CLMA_CHANNEL_5] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_NONE,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLKC_LSB_HZ / CLMA_DIV_8,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLKC_SBUS_HZ / CLMA_DIV_2
    },
    [CLMA_CHANNEL_6] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLKC_LSB_HZ / CLMA_DIV_8,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_CPU_HZ / CLMA_DIV_4
    },
    [CLMA_CHANNEL_7] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLKC_LSB_HZ / CLMA_DIV_8,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_CPU_HZ / CLMA_DIV_4
    },
    [CLMA_CHANNEL_8] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLKC_LSB_HZ / CLMA_DIV_8,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_CPU_HZ / CLMA_DIV_4
    },
    [CLMA_CHANNEL_9] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLKC_LSB_HZ / CLMA_DIV_8,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_CPU_HZ / CLMA_DIV_4
    },
    [CLMA_CHANNEL_10] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLKC_LSB_HZ / CLMA_DIV_8,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_CPU_HZ / CLMA_DIV_4
    },
    [CLMA_CHANNEL_11] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLKC_LSB_HZ / CLMA_DIV_8,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_SBUS_HZ / CLMA_DIV_2
    },
    [CLMA_CHANNEL_12] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLKC_LSB_HZ / CLMA_DIV_8,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_CPU_HZ / CLMA_DIV_2
    },

    /* Channel 13 & 14 are not supported - default to zero/NULL */
    [CLMA_CHANNEL_15] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_MOSC_HZ / CLMA_DIV_32,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLKC_LSB_HZ
    }
};
static R_CLMA0_Type * const gp_clma_reg_base[BSP_FEATURE_CLMA_MAX_CHANNEL] = /* PRQA S 3218 # Advisory R-8.9 */
{
    [CLMA_CHANNEL_0]  = (R_CLMA0_Type *) (uintptr_t) R_CLMA0,
    [CLMA_CHANNEL_1]  = (R_CLMA0_Type *) (uintptr_t) R_CLMA1,
    [CLMA_CHANNEL_2]  = (R_CLMA0_Type *) (uintptr_t) R_CLMA2,
    [CLMA_CHANNEL_3]  = (R_CLMA0_Type *) (uintptr_t) R_CLMA3,
    [CLMA_CHANNEL_4]  = (R_CLMA0_Type *) (uintptr_t) R_CLMA4,
    [CLMA_CHANNEL_5]  = (R_CLMA0_Type *) (uintptr_t) R_CLMA5,
    [CLMA_CHANNEL_6]  = (R_CLMA0_Type *) (uintptr_t) R_CLMA6,
    [CLMA_CHANNEL_7]  = (R_CLMA0_Type *) (uintptr_t) R_CLMA7,
    [CLMA_CHANNEL_8]  = (R_CLMA0_Type *) (uintptr_t) R_CLMA8,
    [CLMA_CHANNEL_9]  = (R_CLMA0_Type *) (uintptr_t) R_CLMA9,
    [CLMA_CHANNEL_10] = (R_CLMA0_Type *) (uintptr_t) R_CLMA10,
    [CLMA_CHANNEL_11] = (R_CLMA0_Type *) (uintptr_t) R_CLMA11,
    [CLMA_CHANNEL_12] = (R_CLMA0_Type *) (uintptr_t) R_CLMA12,
    [CLMA_CHANNEL_13] = NULL,                                                      // Not supported
    [CLMA_CHANNEL_14] = NULL,                                                      // Not supported
    [CLMA_CHANNEL_15] = (R_CLMA0_Type *) (uintptr_t) R_CLMA15
};
#elif (10U == BSP_FEATURE_CLMA_MAX_CHANNEL)
clma_channel_config_t const g_clma_channel_configs[BSP_FEATURE_CLMA_MAX_CHANNEL] = /* PRQA S 3218, 3408, 1504 # Advisory R-8.9 */
{
    [CLMA_CHANNEL_0] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_5_0_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_HSIOSC_HZ / CLMA_DIV_400,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_MOSC_HZ
    },
    [CLMA_CHANNEL_1] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_5_0_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_10_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_LSIOSC_HZ / CLMA_DIV_2,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_WDT_HZ
    },
    [CLMA_CHANNEL_2] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_10_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_5_0_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_HSIOSC_HZ / CLMA_DIV_1600,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_LSIOSC_HZ
    },
    [CLMA_CHANNEL_3] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_NONE,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_MOSC_HZ / CLMA_DIV_8,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_LSB_HZ
    },
    [CLMA_CHANNEL_4] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_NONE,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_HSIOSC_HZ / CLMA_DIV_20,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_LSB_HZ
    },
    [CLMA_CHANNEL_5] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_NONE,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_LSB_HZ / CLMA_DIV_4,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_UHSB_HZ / CLMA_DIV_2
    },
    [CLMA_CHANNEL_6] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_NONE,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_LSB_HZ / CLMA_DIV_4,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_CPU_HZ / CLMA_DIV_4
    },
    [CLMA_CHANNEL_7] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_NONE,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_LSB_HZ / CLMA_DIV_4,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_CPU_HZ / CLMA_DIV_4
    },
    [CLMA_CHANNEL_8] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_NONE,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_LSB_HZ / CLMA_DIV_4,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_CPU_HZ / CLMA_DIV_4
    },
    [CLMA_CHANNEL_9] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_NONE,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_LSB_HZ / CLMA_DIV_4,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_CPU_HZ / CLMA_DIV_4
    }
};
static R_CLMA0_Type * const gp_clma_reg_base[BSP_FEATURE_CLMA_MAX_CHANNEL] = /* PRQA S 3218 # Advisory R-8.9 */
{
    [CLMA_CHANNEL_0] = (R_CLMA0_Type *) (uintptr_t) R_CLMA0,
    [CLMA_CHANNEL_1] = (R_CLMA0_Type *) (uintptr_t) R_CLMA1,
    [CLMA_CHANNEL_2] = (R_CLMA0_Type *) (uintptr_t) R_CLMA2,
    [CLMA_CHANNEL_3] = (R_CLMA0_Type *) (uintptr_t) R_CLMA3,
    [CLMA_CHANNEL_4] = (R_CLMA0_Type *) (uintptr_t) R_CLMA4,
    [CLMA_CHANNEL_5] = (R_CLMA0_Type *) (uintptr_t) R_CLMA5,
    [CLMA_CHANNEL_6] = (R_CLMA0_Type *) (uintptr_t) R_CLMA6,
    [CLMA_CHANNEL_7] = (R_CLMA0_Type *) (uintptr_t) R_CLMA7,
    [CLMA_CHANNEL_8] = (R_CLMA0_Type *) (uintptr_t) R_CLMA8,
    [CLMA_CHANNEL_9] = (R_CLMA0_Type *) (uintptr_t) R_CLMA9
};
#elif (9U == BSP_FEATURE_CLMA_MAX_CHANNEL)
clma_channel_config_t const g_clma_channel_configs[BSP_FEATURE_CLMA_MAX_CHANNEL] = /* PRQA S 3218, 3408, 1504 # Advisory R-8.9 */
{
    [CLMA_CHANNEL_0] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_4_5_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_HSIOSC_HZ / CLMA_DIV_400,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_MOSC_HZ
    },
    [CLMA_CHANNEL_1] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_4_5_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_MOSC_HZ / CLMA_DIV_32,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_HSIOSC_HZ / CLMA_DIV_20
    },
    [CLMA_CHANNEL_2] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_10_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_4_5_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_HSIOSC_HZ / CLMA_DIV_6400,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_LSIOSC_HZ
    },
    [CLMA_CHANNEL_3] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_NONE,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_MOSC_HZ / CLMA_DIV_32,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_LSB_HZ
    },
    [CLMA_CHANNEL_4] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_NONE,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_HSIOSC_HZ / CLMA_DIV_20,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_LSB_HZ
    },
    [CLMA_CHANNEL_5] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_NONE,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLKC_LSB_HZ / CLMA_DIV_8,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLKC_SBUS_HZ / CLMA_DIV_2
    },
    [CLMA_CHANNEL_6] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLKC_LSB_HZ / CLMA_DIV_8,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_CPU_HZ / CLMA_DIV_4
    },
    [CLMA_CHANNEL_7] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLKC_LSB_HZ / CLMA_DIV_8,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_CPU_HZ / CLMA_DIV_4
    },
    [CLMA_CHANNEL_8] =
    {
    .monitored_tolerance = CLMA_TOLERANCE_0_1_PERCENT,
    .sampling_tolerance  = CLMA_TOLERANCE_NONE,
    .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_MOSC_HZ / CLMA_DIV_32,
    .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLKC_LSB_HZ
    }
};
static R_CLMA0_Type * const gp_clma_reg_base[BSP_FEATURE_CLMA_MAX_CHANNEL] = /* PRQA S 3218 # Advisory R-8.9 */
{
    [CLMA_CHANNEL_0] = (R_CLMA0_Type *) (uintptr_t) R_CLMA0,
    [CLMA_CHANNEL_1] = (R_CLMA0_Type *) (uintptr_t) R_CLMA1,
    [CLMA_CHANNEL_2] = (R_CLMA0_Type *) (uintptr_t) R_CLMA2,
    [CLMA_CHANNEL_3] = (R_CLMA0_Type *) (uintptr_t) R_CLMA3,
    [CLMA_CHANNEL_4] = (R_CLMA0_Type *) (uintptr_t) R_CLMA4,
    [CLMA_CHANNEL_5] = (R_CLMA0_Type *) (uintptr_t) R_CLMA5,
    [CLMA_CHANNEL_6] = (R_CLMA0_Type *) (uintptr_t) R_CLMA6,
    [CLMA_CHANNEL_7] = (R_CLMA0_Type *) (uintptr_t) R_CLMA7,
    [CLMA_CHANNEL_8] = (R_CLMA0_Type *) (uintptr_t) R_CLMA8
};
#else
 #error "Unsupported MCU"
#endif

/* PRQA S 3635 ++ # Advisory R-17.2 */
const clock_monitor_api_t g_clock_monitor_on_clma = /* PRQA S 1502 # Rule-2.8 */
{
    .open     = R_CLMA_Open,
    .enable   = R_CLMA_Enable,
    .reset    = R_CLMA_Reset,
    .selfTest = R_CLMA_SelfTest,
    .close    = R_CLMA_Close,
};

/* PRQA S 3635 -- */
/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup CLMA
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

/***********************************************************************************************************************
 * Functions
 **********************************************************************************************************************/

/* PRQA S 1505 ++ # Advisory R-8.7 */

/*******************************************************************************************************************//**
 * Initializes the clock monitor module and applies configurations.
 *
 * The CLMA implementation can accept a CLMA_extended_cfg_t extension parameter.
 *
 * @retval FSP_SUCCESS                    Initialization was successful and clock monitor has started.
 * @retval FSP_ERR_ASSERTION              A required input pointer is NULL.
 * @retval FSP_ERR_ALREADY_OPEN           Module is already open.
 * @retval  FSP_ERR_INVALID_CHANNEL                 Invalid channel number is given.
 * @retval FSP_ERR_INVALID_HW_CONDITION     Invalid channel condition.
 **********************************************************************************************************************/
fsp_err_t R_CLMA_Open (clock_monitor_ctrl_t * const p_ctrl, clock_monitor_cfg_t const * const p_cfg)
{
    clma_instance_ctrl_t * p_instance_ctrl = (clma_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Rule-11.5 */
#if CLMA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ASSERT(NULL != p_cfg);
    FSP_ASSERT(NULL != p_cfg->p_extend);
    FSP_ERROR_RETURN(CLMA_OPEN != p_instance_ctrl->open, FSP_ERR_ALREADY_OPEN);
#endif
    p_instance_ctrl->p_cfg = p_cfg;
    clma_extended_cfg_t const * p_extend = (clma_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Rule-11.5 */

    /* Save register base address. */
    p_instance_ctrl->p_reg = gp_clma_reg_base[p_extend->channel];

    /* Configure the parameters related to a channel */
    p_instance_ctrl->channel_config = g_clma_channel_configs[p_extend->channel];

#if ((18U == BSP_FEATURE_CLMA_MAX_CHANNEL) || (16U == BSP_FEATURE_CLMA_MAX_CHANNEL))
    if ((CLMA_CHANNEL_1 == p_extend->channel) && (0U != CLMA1_CLOCK_SOURCE_WDTB))
    {
        p_instance_ctrl->channel_config = (clma_channel_config_t) {
            .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_LSIOSC_HZ / CLMA_DIV_2,
            .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_WDTB_HZ,
            .sampling_tolerance  = CLMA_TOLERANCE_10_PERCENT,
            .monitored_tolerance = CLMA_TOLERANCE_4_5_PERCENT
        };
    }
    else if ((CLMA_CHANNEL_5 == (uint32_t) p_extend->channel) && (0U != CLMA5_CLOCK_SOURCE_UHSB)) /* PRQA S 1881 # Rule-10.4 */
    {
        p_instance_ctrl->channel_config.monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_UHSB_HZ / CLMA_DIV_2;
    }
    else
    {
        /* No operation */
    }
#elif (9U == BSP_FEATURE_CLMA_MAX_CHANNEL)
    if ((CLMA_CHANNEL_1 == p_extend->channel) && (0U != CLMA1_CLOCK_SOURCE_WDTB))
    {
        p_instance_ctrl->channel_config = (clma_channel_config_t) {
            .sampling_frequency  = (uint32_t) BSP_CFG_CLOCK_CLK_LSIOSC_HZ,
            .monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_WDTB_HZ / CLMA_DIV_2,
            .sampling_tolerance  = CLMA_TOLERANCE_10_PERCENT,
            .monitored_tolerance = CLMA_TOLERANCE_4_5_PERCENT
        };
    }
    else if (((uint32_t) CLMA_CHANNEL_5 == (uint32_t) p_extend->channel) && (0U != CLMA5_CLOCK_SOURCE_UHSB))
    {
        p_instance_ctrl->channel_config.monitored_frequency = (uint32_t) BSP_CFG_CLOCK_CLK_UHSB_HZ / CLMA_DIV_2;
    }
    else
    {
        /* No operation */
    }
#elif (10U == BSP_FEATURE_CLMA_MAX_CHANNEL)
#else

    /* Clock monitor is not supported */
    return FSP_ERR_INVALID_CHANNEL;
#endif

    if (0U != ((((uint32_t) 1U) << (uint32_t) p_extend->channel) & (uint32_t) CLMA_BIT_MASK_CHANNEL_MOSC))
    {
        if ((1U == R_SYS0_A_CLOCK->MOSCS_b.MOSCEN) && (1U != R_SYS0_A_CLOCK->MOSCS_b.MOSCSTAB)) /* PRQA S 0662 */
        {
            return FSP_ERR_INVALID_HW_CONDITION;
        }
    }

    if ((CLMA_CHANNEL_1 == (uint32_t) p_extend->channel) && (0U != CLMA1_CLOCK_SOURCE_WDTB))    /* PRQA S 1881 # Rule-10.4 */
    {
        if ((1U == R_SYS0_A_CLOCK->MOSCS_b.MOSCEN) && (1U != R_SYS0_A_CLOCK->MOSCS_b.MOSCSTAB)) /* PRQA S 0662 */
        {
            return FSP_ERR_INVALID_HW_CONDITION;
        }
    }

    if (0U != ((1U << (uint32_t) p_extend->channel) & (uint32_t) CLMA_BIT_MASK_CHANNEL_HSOSC)) /* PRQA S 1891 */
    {
        if (1U != R_SYS0_A_CLOCK->HSOSCS_b.HSOSCSTAB)                                          /* PRQA S 0662 */
        {
            return FSP_ERR_INVALID_HW_CONDITION;
        }
    }

#if (1U == BSP_FEATURE_CLMA_STOP_DETECTION_IS_AVAILABLE)

    /* Clock Stop Detection Mode condition */
    if (CLMA_IS_CLOCK_STOP_DECTECTION_SUPPORTED(p_extend->channel))
    {
        /* SSCG1 output is used for CLK_SYS_SSCG without frequency division. */
        if ((uint32_t) CLMA_CHANNEL_12 == (uint32_t) p_extend->channel)
        {
 #if (1U == BSP_FEATURE_CLMA_SSCG1_UNDIVIDED_REQUIRED)
            if (0U != R_SYS0_CLOCK->CKS_SSCG1C) /* PRQA S 0662 # DP_MSR_D-1.1_UC1 & DP_MSR_R-1.2_UC1 */
            {
                return FSP_ERR_INVALID_HW_CONDITION;
            }
 #endif
        }

        /* SSCG output is used for CLK_SYS_SSCG without frequency division. */
        else
        {
            if (0U != R_SYS0_CLOCK->CKS_SSCGC) /* PRQA S 0662 */
            {
                return FSP_ERR_INVALID_HW_CONDITION;
            }
        }
    }
#endif

    p_instance_ctrl->p_context = p_cfg->p_context;
    p_instance_ctrl->open      = CLMA_OPEN;

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Enable the clock monitor.
 *
 * @note This function is used to active the clock monitor.
 *
 * @retval FSP_SUCCESS                 Clock monitor is enable successfully.
 * @retval FSP_ERR_ASSERTION           p_ctrl was NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_CLMA_Enable (clock_monitor_ctrl_t * const p_ctrl)                 /* PRQA S 3673 # Rule-8.13 */
{
    clma_instance_ctrl_t * p_instance_ctrl = (clma_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Rule-11.5 */
#if CLMA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(CLMA_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    clma_extended_cfg_t const * p_extend = (clma_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Rule-11.5 */

    R_CLMAKCPROT->CLMAKCPROT = CLMA_WRITE_ACCESS_ENABLE;                                                   /* PRQA S 0662 */

    /* Set threshold frequency limits*/
    clma_limits_t clma_limits;
    r_clma_limit_calculate(&g_clma_channel_configs[p_extend->channel], &clma_limits);
    if (0U == p_instance_ctrl->p_reg->CLMA0CTL)                       /* PRQA S 0662 */
    {
        p_instance_ctrl->p_reg->CLMA0CMPL = clma_limits.lower_limit;  /* PRQA S 0662 */
        p_instance_ctrl->p_reg->CLMA0CMPH = clma_limits.higher_limit; /* PRQA S 0662 */
    }

/*  Enable backup clock feature if supported */
#if (1U == BSP_FEATURE_CLMA_BACKUP_CLOCK_IS_AVAILABLE)
    R_CLMAC->CLMABCE = 1U;             /* PRQA S 0662 */
#endif

/* Enable clock stop detection if supported */
#if (1U == BSP_FEATURE_CLMA_STOP_DETECTION_IS_AVAILABLE)
    if (CLMA_IS_CLOCK_STOP_DECTECTION_SUPPORTED(p_extend->channel) &&
        (0U == p_instance_ctrl->p_reg->CLMA0CTL))                 /* PRQA S 0662 */
    {
        p_instance_ctrl->p_reg->CLMA0STPDTEN = 1U;                /* PRQA S 0662 */
    }
    else
    {
        p_instance_ctrl->p_reg->CLMA0STPDTEN = 0U;                /* PRQA S 0662 */
    }
#endif

    p_instance_ctrl->p_reg->CLMA0CTL = 1U;                        /* PRQA S 0662 */
    R_CLMAKCPROT->CLMAKCPROT         = CLMA_WRITE_ACCESS_DISABLE; /* PRQA S 0662 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * Reset the clock monitor.
 *
 * @note This function can not reset all the channels at once.
 *
 * @retval FSP_SUCCESS                 Clock monitor reset successfully.
 * @retval FSP_ERR_ASSERTION           p_ctrl was NULL.
 * @retval FSP_ERR_NOT_OPEN            The instance is not opened.
 **********************************************************************************************************************/
fsp_err_t R_CLMA_Reset (clock_monitor_ctrl_t * const p_ctrl)                  /* PRQA S 3673 # Rule-8.13 */
{
    clma_instance_ctrl_t * p_instance_ctrl = (clma_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Rule-11.5 */
#if CLMA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(CLMA_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    clma_extended_cfg_t const * p_extend = (clma_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Rule-11.5 */

    R_CLMAKCPROT->CLMAKCPROT = CLMA_WRITE_ACCESS_ENABLE;                                                   /* PRQA S 0662 */

    /* Enter self-test mode and mask error signals during reset */
    R_CLMAC->CLMATEST         |= ((uint32_t) 1U << ((uint32_t) p_extend->channel + 3U));                   /* PRQA S 0662 */
    R_CLMAC->CLMATEST_b.ERRMSK = 1U;                                                                       /* PRQA S 0662 */
    R_CLMAC->CLMATEST_b.RESCLM = 1U;                                                                       /* PRQA S 0662 */

    /*Wait Clock Monitor Reset Time*/
    R_BSP_SoftwareDelay(1U +
                        ((CLMA_RESET_WAIT_TIME * BSP_DELAY_UNITS_SECONDS) /                                /* PRQA S 0662, 4521 */
                         p_instance_ctrl->channel_config.sampling_frequency),
                        BSP_DELAY_UNITS_MICROSECONDS);

    /* Clear reset trigger and unmask error signals */
    R_CLMAC->CLMATEST_b.RESCLM = 0;                                            /* PRQA S 0662 */
    R_CLMAC->CLMATEST_b.ERRMSK = 0;                                            /* PRQA S 0662 */
    R_CLMAC->CLMATEST         &= ~(1U << ((uint32_t) p_extend->channel + 3U)); /* PRQA S 0662, 4521, 1891 */
    R_CLMAKCPROT->CLMAKCPROT   = CLMA_WRITE_ACCESS_DISABLE;                    /* PRQA S 0662 */

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * The self-diagnosis of the Clock Monitor
 *
 * @note This is a self-diagnosis function for the clock monitors. Each clock monitor can be tested individually.
 * This function returns the result of Self-Test.
 *
 * @retval FSP_SUCCESS                                    Clock monitor Selfest passed successfully.
 * @retval FSP_ERR_ASSERTION                              Either p_ctrl or Clock Monitor Failure.
 * @retval FSP_ERR_NOT_OPEN                               The instance is not opened.
 * @retval FSP_ERR_CLOCK_MONITOR_SELFTEST_FAIL            Clock monitor selftest result is fail.
 **********************************************************************************************************************/
fsp_err_t R_CLMA_SelfTest (clock_monitor_ctrl_t * const p_ctrl)               /* PRQA S 3673 # Rule-8.13 */
{
    clma_instance_ctrl_t * p_instance_ctrl = (clma_instance_ctrl_t *) p_ctrl; /* PRQA S 0316, 3678 # Rule-11.5 */
#if CLMA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(CLMA_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif
    clma_extended_cfg_t const * p_extend        = (clma_extended_cfg_t const *) p_instance_ctrl->p_cfg->p_extend; /* PRQA S 0316 # Rule-11.5 */
    clma_self_test_status_t     selftest_status = CLMA_SELF_TEST_STATUS_PASS;

    R_CLMAKCPROT->CLMAKCPROT = CLMA_WRITE_ACCESS_ENABLE;                                                          /* PRQA S 0662 */

    /* Set the threshold to a value which generates an error. */
    clma_limits_t clma_limits;
    r_clma_limit_calculate(&p_instance_ctrl->channel_config, &clma_limits);
    if (0U == p_instance_ctrl->p_reg->CLMA0CTL)                                                /* PRQA S 0662 */
    {
        p_instance_ctrl->p_reg->CLMA0CMPL = CLMA_SELFTEST_LIMIT_LOW;                           /* PRQA S 0662 */
        p_instance_ctrl->p_reg->CLMA0CMPH = CLMA_SELFTEST_LIMIT_HIGH;                          /* PRQA S 0662 */
    }

    R_CLMAC->CLMATEST               |= ((uint32_t) 1U << ((uint32_t) p_extend->channel + 3U)); /* PRQA S 0662, 4521 */
    R_CLMAC->CLMATEST_b.ERRMSK      |= 1U;                                                     /* PRQA S 0662 */
    p_instance_ctrl->p_reg->CLMA0CTL = 1U;                                                     /* PRQA S 0662 */

    /* Wait Clock Error Detection Time */
    R_BSP_SoftwareDelay(1U +
                        ((CLMA_SELFTEST_WAIT_TIME * (uint32_t) BSP_DELAY_UNITS_SECONDS) /      /* PRQA S 4521 */
                         p_instance_ctrl->channel_config.sampling_frequency),
                        BSP_DELAY_UNITS_MICROSECONDS);

    /* Check if error was detected */
    if (0U != (R_CLMAC->CLMATESTS & (1U << (uint32_t) (p_extend->channel))))                   /* PRQA S 0662, 1891, 3395 */
    {
        R_CLMAC->CLMATEST_b.RESCLM = 1U;                                                       /* PRQA S 0662 */

        /*Wait Clock Monitor Reset Time*/
        R_BSP_SoftwareDelay(1U +
                            ((CLMA_RESET_WAIT_TIME * (uint32_t) BSP_DELAY_UNITS_SECONDS) /     /* PRQA S 4521 */
                             p_instance_ctrl->channel_config.sampling_frequency),
                            BSP_DELAY_UNITS_MICROSECONDS);

        R_CLMAC->CLMATEST_b.RESCLM = 0U;                                                       /* PRQA S 0662 */
        R_CLMAC->CLMATEST_b.ERRMSK = 0U;                                                       /* PRQA S 0662 */
        R_CLMAC->CLMATEST         &= (uint32_t) ~(1UL << ((uint32_t) p_extend->channel + 3U)); /* PRQA S 0662, 4521 */
        /* Restore normal threshold frequency limits */
        r_clma_limit_calculate(&p_instance_ctrl->channel_config, &clma_limits);
        if (0U == p_instance_ctrl->p_reg->CLMA0CTL)                                            /* PRQA S 0662 */
        {
            p_instance_ctrl->p_reg->CLMA0CMPL = clma_limits.lower_limit;                       /* PRQA S 0662 */
            p_instance_ctrl->p_reg->CLMA0CMPH = clma_limits.higher_limit;                      /* PRQA S 0662 */
        }

        /* Mark self-test as passed */
        p_instance_ctrl->p_reg->CLMA0CTL = 1U;                                                 /* PRQA S 0662 */
        selftest_status = CLMA_SELF_TEST_STATUS_PASS;
    }
    else
    {
        /* Error not detected and self-test failed */
        R_CLMAC->CLMATEST &= ~(1U << ((uint32_t) p_extend->channel + 3U)); /* PRQA S 0662, 4521, 1891 */
        selftest_status    = CLMA_SELF_TEST_STATUS_FAIL;
    }

    R_CLMAKCPROT->CLMAKCPROT = CLMA_WRITE_ACCESS_DISABLE;                  /* PRQA S 0662 */

    /* Check the self-test status*/
    if (CLMA_SELF_TEST_STATUS_PASS == selftest_status)
    {
        return FSP_SUCCESS;
    }
    else
    {
        /* Self-test failed*/
        return FSP_ERR_CLOCK_MONITOR_SELFTEST_FAIL;
    }
}

/*******************************************************************************************************************//**
 * Close the CLMA module driver.
 *
 * Implements @ref clock_monitor_api_t::close
 *
 * @retval FSP_SUCCESS             Configuration was successful.
 * @retval FSP_ERR_ASSERTION       p_ctrl is NULL.
 * @retval FSP_ERR_NOT_OPEN        The driver is not opened.
 *
 **********************************************************************************************************************/
fsp_err_t R_CLMA_Close (clock_monitor_ctrl_t * const p_ctrl)
{
    clma_instance_ctrl_t * p_instance_ctrl = (clma_instance_ctrl_t *) p_ctrl; /* PRQA S 0316 # Rule-11.5 */
#if CLMA_CFG_PARAM_CHECKING_ENABLE
    FSP_ASSERT(NULL != p_ctrl);
    FSP_ERROR_RETURN(CLMA_OPEN == p_instance_ctrl->open, FSP_ERR_NOT_OPEN);
#endif

    /* Mark driver as closed */
    p_instance_ctrl->open = 0U;

    return FSP_SUCCESS;
}

/* PRQA S 1505 -- */

/*******************************************************************************************************************//**
 * @} (end addtogroup CLMA)
 **********************************************************************************************************************/

/***********************************************************************************************************************
 * Private Functions
 **********************************************************************************************************************/

/*******************************************************************************************************************//**
 * Calculates the limits for CLMA.
 *
 * Implements the algorithm based on the configuration of the CLMA channel.
 *
 * The lower and upper limits are calculated based on the formula:
 * Lower limit = ((CLMA monitored frequency * (1.0 - monitored frequency tolerance)) /
 *                (CLMA sampling frequency * (1.0 + sampling frequency tolerance))) * 16.0 - 1.0
 *
 * Upper limit = ((CLMA monitored frequency * (1.0 + monitored frequency tolerance)) /
 *                (CLMA sampling frequency * (1.0 - sampling frequency tolerance))) * 16.0 + 1.0
 *
 * @param[in]    channel_config  configuration of the CLMA channel
 * @param[in]    limits          limits of clma channel
 * @retval       Limits of CLMA
 **********************************************************************************************************************/
static void r_clma_limit_calculate (clma_channel_config_t const * channel_config, clma_limits_t * limits)
{
    /* PRQA S 5209 ++ # Advisory D-4.6 */
    double lower_limit_calculated;
    double higher_limit_calculated;

    /* PRQA S 5209 -- */

    limits->lower_limit  = 0x0000;
    limits->higher_limit = 0x0000;

    /* PRQA S 5209 ++ # Advisory D-4.6 */
    /* Calculate lower limit */
    lower_limit_calculated =
        (((double) channel_config->monitored_frequency *
          (1.0 - (double) channel_config->monitored_tolerance)) /
         ((double) channel_config->sampling_frequency *
          (1.0 + (double) channel_config->sampling_tolerance))) *
        16.0 - 1.0;                    /* PRQA S 3395 */
    /* PRQA S 5209 -- */

    limits->lower_limit = (uint16_t) lower_limit_calculated;

    /* PRQA S 5209 ++ # Advisory D-4.6 */
    /* Calculate higher limit */
    higher_limit_calculated =
        (((double) channel_config->monitored_frequency *
          (1.0 + (double) channel_config->monitored_tolerance)) /
         ((double) channel_config->sampling_frequency *
          (1.0 - (double) channel_config->sampling_tolerance))) *
        16.0 + 1.0;                    /* PRQA S 3395 */
    /* PRQA S 5209 -- */

    limits->higher_limit = (uint16_t) higher_limit_calculated;

    /* Ensure the lower limit is at least 1 */
    if (limits->lower_limit < (uint16_t) 0x0001)
    {
        limits->lower_limit = (uint16_t) 0x0001;
    }

    /* Ensure the higher limit is always at least 3 greater than the lower limit */
    if (limits->higher_limit < limits->lower_limit + (uint16_t) 0x0003) /* PRQA S 3397 */
    {
        limits->higher_limit = limits->lower_limit + (uint16_t) 0x0003;
    }
}
