/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/* PRQA S 0292 ++ # DP_MSR_D-1.1_UC1 */

/*******************************************************************************************************************//**
 * @addtogroup TPTM
 * @{
 **********************************************************************************************************************/

/* PRQA S 0292 -- */

#ifndef R_TPTM_H
#define R_TPTM_H

/***********************************************************************************************************************
 * Includes
 **********************************************************************************************************************/
#include "bsp_api.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER
#include "r_tptm_cfg.h"
#include "r_tptm_api.h"

/***********************************************************************************************************************
 * Macro definitions
 **********************************************************************************************************************/

/* "TPTM" in ASCII, used to determine if channel is open. */
#define TPTM_OPEN      (0x5450544D)
#define TPTM_CLOSE     (0x00000000U)

#define TPTM_FALSE     (0U)
#define TPTM_TRUE      (1U)

#define TPTM_PE_NUM    (7U)

/***********************************************************************************************************************
 * Typedef definitions
 **********************************************************************************************************************/

/** Trigger Select Register of Up Timer for PEn. */

typedef enum e_tptm_trigger_select_up_timer      /* PRQA S 1536 EOF # Advisory R-2.4 */
{
    TPTM_TRIGGER_SELECT_UP_TIMER_GLOBAL_DISABLE, ///< Up counter is controlled by TPTMnURUN, TPTMnURRUN, TPTMnUST
    TPTM_TRIGGER_SELECT_UP_TIMER_GLOBAL_ENABLE,  ///< Up counter is controlled by simultaneous control register (TPTMGgURUN, TPTMGgURRUN, TPTMGgUSTP)
} tptm_trigger_select_up_timer_t;

#if BSP_FEATURE_TPTM_INTERRUPT_UP_TIMER
typedef enum e_tptm_config_interrupt_up_timer
{
    TPTM_CONFIG_INTERRUPT_UP_TIMER_INDEPENDENTLY, ///< A new up timer interrupt (INTTPTMUni) can be generated independently of the value TPTMnUCSTR.UnSTRi
    TPTM_CONFIG_INTERRUPT_UP_TIMER_DEPENDENTLY,   ///< A new up timer interrupt (INTTPTMUni) is generated only when TPTMnUCSTR.U0CSTRi = 0 and TPTMnUCSTR.U1CSTRi = 0
} tptm_config_interrupt_up_timer_t;
#endif

typedef enum e_tptm_use_global_channel
{
    TPTM_USE_GLOBAL_CHANNEL_0,         ///< PEn use global channel 0
    TPTM_USE_GLOBAL_CHANNEL_1,         ///< PEn use global channel 1
    TPTM_UNUSE_GLOBAL_CHANNEL,         ///< PEn not use global channel
} tptm_use_global_channel_t;

typedef enum e_tptm_clock_div
{
    TPTM_CLOCK_DIV_1,                  ///< Count_clock = cpu_clk/1
    TPTM_CLOCK_DIV_2,                  ///< Count_clock = cpu_clk/2
    TPTM_CLOCK_DIV_3,                  ///< Count_clock = cpu_clk/3
    TPTM_CLOCK_DIV_4,                  ///< Count_clock = cpu_clk/4
    TPTM_CLOCK_DIV_5,                  ///< Count_clock = cpu_clk/5
    TPTM_CLOCK_DIV_6,                  ///< Count_clock = cpu_clk/6
    TPTM_CLOCK_DIV_7,                  ///< Count_clock = cpu_clk/7
    TPTM_CLOCK_DIV_8,                  ///< Count_clock = cpu_clk/8
    TPTM_CLOCK_DIV_9,                  ///< Count_clock = cpu_clk/9
    TPTM_CLOCK_DIV_10,                 ///< Count_clock = cpu_clk/10
    TPTM_CLOCK_DIV_11,                 ///< Count_clock = cpu_clk/11
    TPTM_CLOCK_DIV_12,                 ///< Count_clock = cpu_clk/12
    TPTM_CLOCK_DIV_13,                 ///< Count_clock = cpu_clk/13
    TPTM_CLOCK_DIV_14,                 ///< Count_clock = cpu_clk/14
    TPTM_CLOCK_DIV_15,                 ///< Count_clock = cpu_clk/15
    TPTM_CLOCK_DIV_16,                 ///< Count_clock = cpu_clk/16
    TPTM_CLOCK_DIV_17,                 ///< Count_clock = cpu_clk/17
    TPTM_CLOCK_DIV_18,                 ///< Count_clock = cpu_clk/18
    TPTM_CLOCK_DIV_19,                 ///< Count_clock = cpu_clk/19
    TPTM_CLOCK_DIV_20,                 ///< Count_clock = cpu_clk/20
    TPTM_CLOCK_DIV_21,                 ///< Count_clock = cpu_clk/21
    TPTM_CLOCK_DIV_22,                 ///< Count_clock = cpu_clk/22
    TPTM_CLOCK_DIV_23,                 ///< Count_clock = cpu_clk/23
    TPTM_CLOCK_DIV_24,                 ///< Count_clock = cpu_clk/24
    TPTM_CLOCK_DIV_25,                 ///< Count_clock = cpu_clk/25
    TPTM_CLOCK_DIV_26,                 ///< Count_clock = cpu_clk/26
    TPTM_CLOCK_DIV_27,                 ///< Count_clock = cpu_clk/27
    TPTM_CLOCK_DIV_28,                 ///< Count_clock = cpu_clk/28
    TPTM_CLOCK_DIV_29,                 ///< Count_clock = cpu_clk/29
    TPTM_CLOCK_DIV_30,                 ///< Count_clock = cpu_clk/30
    TPTM_CLOCK_DIV_31,                 ///< Count_clock = cpu_clk/31
    TPTM_CLOCK_DIV_32,                 ///< Count_clock = cpu_clk/32
    TPTM_CLOCK_DIV_33,                 ///< Count_clock = cpu_clk/33
    TPTM_CLOCK_DIV_34,                 ///< Count_clock = cpu_clk/34
    TPTM_CLOCK_DIV_35,                 ///< Count_clock = cpu_clk/35
    TPTM_CLOCK_DIV_36,                 ///< Count_clock = cpu_clk/36
    TPTM_CLOCK_DIV_37,                 ///< Count_clock = cpu_clk/37
    TPTM_CLOCK_DIV_38,                 ///< Count_clock = cpu_clk/38
    TPTM_CLOCK_DIV_39,                 ///< Count_clock = cpu_clk/39
    TPTM_CLOCK_DIV_40,                 ///< Count_clock = cpu_clk/40
    TPTM_CLOCK_DIV_41,                 ///< Count_clock = cpu_clk/41
    TPTM_CLOCK_DIV_42,                 ///< Count_clock = cpu_clk/42
    TPTM_CLOCK_DIV_43,                 ///< Count_clock = cpu_clk/43
    TPTM_CLOCK_DIV_44,                 ///< Count_clock = cpu_clk/44
    TPTM_CLOCK_DIV_45,                 ///< Count_clock = cpu_clk/45
    TPTM_CLOCK_DIV_46,                 ///< Count_clock = cpu_clk/46
    TPTM_CLOCK_DIV_47,                 ///< Count_clock = cpu_clk/47
    TPTM_CLOCK_DIV_48,                 ///< Count_clock = cpu_clk/48
    TPTM_CLOCK_DIV_49,                 ///< Count_clock = cpu_clk/49
    TPTM_CLOCK_DIV_50,                 ///< Count_clock = cpu_clk/50
    TPTM_CLOCK_DIV_51,                 ///< Count_clock = cpu_clk/51
    TPTM_CLOCK_DIV_52,                 ///< Count_clock = cpu_clk/52
    TPTM_CLOCK_DIV_53,                 ///< Count_clock = cpu_clk/53
    TPTM_CLOCK_DIV_54,                 ///< Count_clock = cpu_clk/54
    TPTM_CLOCK_DIV_55,                 ///< Count_clock = cpu_clk/55
    TPTM_CLOCK_DIV_56,                 ///< Count_clock = cpu_clk/56
    TPTM_CLOCK_DIV_57,                 ///< Count_clock = cpu_clk/57
    TPTM_CLOCK_DIV_58,                 ///< Count_clock = cpu_clk/58
    TPTM_CLOCK_DIV_59,                 ///< Count_clock = cpu_clk/59
    TPTM_CLOCK_DIV_60,                 ///< Count_clock = cpu_clk/60
    TPTM_CLOCK_DIV_61,                 ///< Count_clock = cpu_clk/61
    TPTM_CLOCK_DIV_62,                 ///< Count_clock = cpu_clk/62
    TPTM_CLOCK_DIV_63,                 ///< Count_clock = cpu_clk/63
    TPTM_CLOCK_DIV_64,                 ///< Count_clock = cpu_clk/64
    TPTM_CLOCK_DIV_65,                 ///< Count_clock = cpu_clk/65
    TPTM_CLOCK_DIV_66,                 ///< Count_clock = cpu_clk/66
    TPTM_CLOCK_DIV_67,                 ///< Count_clock = cpu_clk/67
    TPTM_CLOCK_DIV_68,                 ///< Count_clock = cpu_clk/68
    TPTM_CLOCK_DIV_69,                 ///< Count_clock = cpu_clk/69
    TPTM_CLOCK_DIV_70,                 ///< Count_clock = cpu_clk/70
    TPTM_CLOCK_DIV_71,                 ///< Count_clock = cpu_clk/71
    TPTM_CLOCK_DIV_72,                 ///< Count_clock = cpu_clk/72
    TPTM_CLOCK_DIV_73,                 ///< Count_clock = cpu_clk/73
    TPTM_CLOCK_DIV_74,                 ///< Count_clock = cpu_clk/74
    TPTM_CLOCK_DIV_75,                 ///< Count_clock = cpu_clk/75
    TPTM_CLOCK_DIV_76,                 ///< Count_clock = cpu_clk/76
    TPTM_CLOCK_DIV_77,                 ///< Count_clock = cpu_clk/77
    TPTM_CLOCK_DIV_78,                 ///< Count_clock = cpu_clk/78
    TPTM_CLOCK_DIV_79,                 ///< Count_clock = cpu_clk/79
    TPTM_CLOCK_DIV_80,                 ///< Count_clock = cpu_clk/80
    TPTM_CLOCK_DIV_81,                 ///< Count_clock = cpu_clk/81
    TPTM_CLOCK_DIV_82,                 ///< Count_clock = cpu_clk/82
    TPTM_CLOCK_DIV_83,                 ///< Count_clock = cpu_clk/83
    TPTM_CLOCK_DIV_84,                 ///< Count_clock = cpu_clk/84
    TPTM_CLOCK_DIV_85,                 ///< Count_clock = cpu_clk/85
    TPTM_CLOCK_DIV_86,                 ///< Count_clock = cpu_clk/86
    TPTM_CLOCK_DIV_87,                 ///< Count_clock = cpu_clk/87
    TPTM_CLOCK_DIV_88,                 ///< Count_clock = cpu_clk/88
    TPTM_CLOCK_DIV_89,                 ///< Count_clock = cpu_clk/89
    TPTM_CLOCK_DIV_90,                 ///< Count_clock = cpu_clk/90
    TPTM_CLOCK_DIV_91,                 ///< Count_clock = cpu_clk/91
    TPTM_CLOCK_DIV_92,                 ///< Count_clock = cpu_clk/92
    TPTM_CLOCK_DIV_93,                 ///< Count_clock = cpu_clk/93
    TPTM_CLOCK_DIV_94,                 ///< Count_clock = cpu_clk/94
    TPTM_CLOCK_DIV_95,                 ///< Count_clock = cpu_clk/95
    TPTM_CLOCK_DIV_96,                 ///< Count_clock = cpu_clk/96
    TPTM_CLOCK_DIV_97,                 ///< Count_clock = cpu_clk/97
    TPTM_CLOCK_DIV_98,                 ///< Count_clock = cpu_clk/98
    TPTM_CLOCK_DIV_99,                 ///< Count_clock = cpu_clk/99
    TPTM_CLOCK_DIV_100,                ///< Count_clock = cpu_clk/100
    TPTM_CLOCK_DIV_101,                ///< Count_clock = cpu_clk/101
    TPTM_CLOCK_DIV_102,                ///< Count_clock = cpu_clk/102
    TPTM_CLOCK_DIV_103,                ///< Count_clock = cpu_clk/103
    TPTM_CLOCK_DIV_104,                ///< Count_clock = cpu_clk/104
    TPTM_CLOCK_DIV_105,                ///< Count_clock = cpu_clk/105
    TPTM_CLOCK_DIV_106,                ///< Count_clock = cpu_clk/106
    TPTM_CLOCK_DIV_107,                ///< Count_clock = cpu_clk/107
    TPTM_CLOCK_DIV_108,                ///< Count_clock = cpu_clk/108
    TPTM_CLOCK_DIV_109,                ///< Count_clock = cpu_clk/109
    TPTM_CLOCK_DIV_110,                ///< Count_clock = cpu_clk/110
    TPTM_CLOCK_DIV_111,                ///< Count_clock = cpu_clk/111
    TPTM_CLOCK_DIV_112,                ///< Count_clock = cpu_clk/112
    TPTM_CLOCK_DIV_113,                ///< Count_clock = cpu_clk/113
    TPTM_CLOCK_DIV_114,                ///< Count_clock = cpu_clk/114
    TPTM_CLOCK_DIV_115,                ///< Count_clock = cpu_clk/115
    TPTM_CLOCK_DIV_116,                ///< Count_clock = cpu_clk/116
    TPTM_CLOCK_DIV_117,                ///< Count_clock = cpu_clk/117
    TPTM_CLOCK_DIV_118,                ///< Count_clock = cpu_clk/118
    TPTM_CLOCK_DIV_119,                ///< Count_clock = cpu_clk/119
    TPTM_CLOCK_DIV_120,                ///< Count_clock = cpu_clk/120
    TPTM_CLOCK_DIV_121,                ///< Count_clock = cpu_clk/121
    TPTM_CLOCK_DIV_122,                ///< Count_clock = cpu_clk/122
    TPTM_CLOCK_DIV_123,                ///< Count_clock = cpu_clk/123
    TPTM_CLOCK_DIV_124,                ///< Count_clock = cpu_clk/124
    TPTM_CLOCK_DIV_125,                ///< Count_clock = cpu_clk/125
    TPTM_CLOCK_DIV_126,                ///< Count_clock = cpu_clk/126
    TPTM_CLOCK_DIV_127,                ///< Count_clock = cpu_clk/127
    TPTM_CLOCK_DIV_128,                ///< Count_clock = cpu_clk/128
    TPTM_CLOCK_DIV_129,                ///< Count_clock = cpu_clk/129
    TPTM_CLOCK_DIV_130,                ///< Count_clock = cpu_clk/130
    TPTM_CLOCK_DIV_131,                ///< Count_clock = cpu_clk/131
    TPTM_CLOCK_DIV_132,                ///< Count_clock = cpu_clk/132
    TPTM_CLOCK_DIV_133,                ///< Count_clock = cpu_clk/133
    TPTM_CLOCK_DIV_134,                ///< Count_clock = cpu_clk/134
    TPTM_CLOCK_DIV_135,                ///< Count_clock = cpu_clk/135
    TPTM_CLOCK_DIV_136,                ///< Count_clock = cpu_clk/136
    TPTM_CLOCK_DIV_137,                ///< Count_clock = cpu_clk/137
    TPTM_CLOCK_DIV_138,                ///< Count_clock = cpu_clk/138
    TPTM_CLOCK_DIV_139,                ///< Count_clock = cpu_clk/139
    TPTM_CLOCK_DIV_140,                ///< Count_clock = cpu_clk/140
    TPTM_CLOCK_DIV_141,                ///< Count_clock = cpu_clk/141
    TPTM_CLOCK_DIV_142,                ///< Count_clock = cpu_clk/142
    TPTM_CLOCK_DIV_143,                ///< Count_clock = cpu_clk/143
    TPTM_CLOCK_DIV_144,                ///< Count_clock = cpu_clk/144
    TPTM_CLOCK_DIV_145,                ///< Count_clock = cpu_clk/145
    TPTM_CLOCK_DIV_146,                ///< Count_clock = cpu_clk/146
    TPTM_CLOCK_DIV_147,                ///< Count_clock = cpu_clk/147
    TPTM_CLOCK_DIV_148,                ///< Count_clock = cpu_clk/148
    TPTM_CLOCK_DIV_149,                ///< Count_clock = cpu_clk/149
    TPTM_CLOCK_DIV_150,                ///< Count_clock = cpu_clk/150
    TPTM_CLOCK_DIV_151,                ///< Count_clock = cpu_clk/151
    TPTM_CLOCK_DIV_152,                ///< Count_clock = cpu_clk/152
    TPTM_CLOCK_DIV_153,                ///< Count_clock = cpu_clk/153
    TPTM_CLOCK_DIV_154,                ///< Count_clock = cpu_clk/154
    TPTM_CLOCK_DIV_155,                ///< Count_clock = cpu_clk/155
    TPTM_CLOCK_DIV_156,                ///< Count_clock = cpu_clk/156
    TPTM_CLOCK_DIV_157,                ///< Count_clock = cpu_clk/157
    TPTM_CLOCK_DIV_158,                ///< Count_clock = cpu_clk/158
    TPTM_CLOCK_DIV_159,                ///< Count_clock = cpu_clk/159
    TPTM_CLOCK_DIV_160,                ///< Count_clock = cpu_clk/160
    TPTM_CLOCK_DIV_161,                ///< Count_clock = cpu_clk/161
    TPTM_CLOCK_DIV_162,                ///< Count_clock = cpu_clk/162
    TPTM_CLOCK_DIV_163,                ///< Count_clock = cpu_clk/163
    TPTM_CLOCK_DIV_164,                ///< Count_clock = cpu_clk/164
    TPTM_CLOCK_DIV_165,                ///< Count_clock = cpu_clk/165
    TPTM_CLOCK_DIV_166,                ///< Count_clock = cpu_clk/166
    TPTM_CLOCK_DIV_167,                ///< Count_clock = cpu_clk/167
    TPTM_CLOCK_DIV_168,                ///< Count_clock = cpu_clk/168
    TPTM_CLOCK_DIV_169,                ///< Count_clock = cpu_clk/169
    TPTM_CLOCK_DIV_170,                ///< Count_clock = cpu_clk/170
    TPTM_CLOCK_DIV_171,                ///< Count_clock = cpu_clk/171
    TPTM_CLOCK_DIV_172,                ///< Count_clock = cpu_clk/172
    TPTM_CLOCK_DIV_173,                ///< Count_clock = cpu_clk/173
    TPTM_CLOCK_DIV_174,                ///< Count_clock = cpu_clk/174
    TPTM_CLOCK_DIV_175,                ///< Count_clock = cpu_clk/175
    TPTM_CLOCK_DIV_176,                ///< Count_clock = cpu_clk/176
    TPTM_CLOCK_DIV_177,                ///< Count_clock = cpu_clk/177
    TPTM_CLOCK_DIV_178,                ///< Count_clock = cpu_clk/178
    TPTM_CLOCK_DIV_179,                ///< Count_clock = cpu_clk/179
    TPTM_CLOCK_DIV_180,                ///< Count_clock = cpu_clk/180
    TPTM_CLOCK_DIV_181,                ///< Count_clock = cpu_clk/181
    TPTM_CLOCK_DIV_182,                ///< Count_clock = cpu_clk/182
    TPTM_CLOCK_DIV_183,                ///< Count_clock = cpu_clk/183
    TPTM_CLOCK_DIV_184,                ///< Count_clock = cpu_clk/184
    TPTM_CLOCK_DIV_185,                ///< Count_clock = cpu_clk/185
    TPTM_CLOCK_DIV_186,                ///< Count_clock = cpu_clk/186
    TPTM_CLOCK_DIV_187,                ///< Count_clock = cpu_clk/187
    TPTM_CLOCK_DIV_188,                ///< Count_clock = cpu_clk/188
    TPTM_CLOCK_DIV_189,                ///< Count_clock = cpu_clk/189
    TPTM_CLOCK_DIV_190,                ///< Count_clock = cpu_clk/190
    TPTM_CLOCK_DIV_191,                ///< Count_clock = cpu_clk/191
    TPTM_CLOCK_DIV_192,                ///< Count_clock = cpu_clk/192
    TPTM_CLOCK_DIV_193,                ///< Count_clock = cpu_clk/193
    TPTM_CLOCK_DIV_194,                ///< Count_clock = cpu_clk/194
    TPTM_CLOCK_DIV_195,                ///< Count_clock = cpu_clk/195
    TPTM_CLOCK_DIV_196,                ///< Count_clock = cpu_clk/196
    TPTM_CLOCK_DIV_197,                ///< Count_clock = cpu_clk/197
    TPTM_CLOCK_DIV_198,                ///< Count_clock = cpu_clk/198
    TPTM_CLOCK_DIV_199,                ///< Count_clock = cpu_clk/199
    TPTM_CLOCK_DIV_200,                ///< Count_clock = cpu_clk/200
    TPTM_CLOCK_DIV_201,                ///< Count_clock = cpu_clk/201
    TPTM_CLOCK_DIV_202,                ///< Count_clock = cpu_clk/202
    TPTM_CLOCK_DIV_203,                ///< Count_clock = cpu_clk/203
    TPTM_CLOCK_DIV_204,                ///< Count_clock = cpu_clk/204
    TPTM_CLOCK_DIV_205,                ///< Count_clock = cpu_clk/205
    TPTM_CLOCK_DIV_206,                ///< Count_clock = cpu_clk/206
    TPTM_CLOCK_DIV_207,                ///< Count_clock = cpu_clk/207
    TPTM_CLOCK_DIV_208,                ///< Count_clock = cpu_clk/208
    TPTM_CLOCK_DIV_209,                ///< Count_clock = cpu_clk/209
    TPTM_CLOCK_DIV_210,                ///< Count_clock = cpu_clk/210
    TPTM_CLOCK_DIV_211,                ///< Count_clock = cpu_clk/211
    TPTM_CLOCK_DIV_212,                ///< Count_clock = cpu_clk/212
    TPTM_CLOCK_DIV_213,                ///< Count_clock = cpu_clk/213
    TPTM_CLOCK_DIV_214,                ///< Count_clock = cpu_clk/214
    TPTM_CLOCK_DIV_215,                ///< Count_clock = cpu_clk/215
    TPTM_CLOCK_DIV_216,                ///< Count_clock = cpu_clk/216
    TPTM_CLOCK_DIV_217,                ///< Count_clock = cpu_clk/217
    TPTM_CLOCK_DIV_218,                ///< Count_clock = cpu_clk/218
    TPTM_CLOCK_DIV_219,                ///< Count_clock = cpu_clk/219
    TPTM_CLOCK_DIV_220,                ///< Count_clock = cpu_clk/220
    TPTM_CLOCK_DIV_221,                ///< Count_clock = cpu_clk/221
    TPTM_CLOCK_DIV_222,                ///< Count_clock = cpu_clk/222
    TPTM_CLOCK_DIV_223,                ///< Count_clock = cpu_clk/223
    TPTM_CLOCK_DIV_224,                ///< Count_clock = cpu_clk/224
    TPTM_CLOCK_DIV_225,                ///< Count_clock = cpu_clk/225
    TPTM_CLOCK_DIV_226,                ///< Count_clock = cpu_clk/226
    TPTM_CLOCK_DIV_227,                ///< Count_clock = cpu_clk/227
    TPTM_CLOCK_DIV_228,                ///< Count_clock = cpu_clk/228
    TPTM_CLOCK_DIV_229,                ///< Count_clock = cpu_clk/229
    TPTM_CLOCK_DIV_230,                ///< Count_clock = cpu_clk/230
    TPTM_CLOCK_DIV_231,                ///< Count_clock = cpu_clk/231
    TPTM_CLOCK_DIV_232,                ///< Count_clock = cpu_clk/232
    TPTM_CLOCK_DIV_233,                ///< Count_clock = cpu_clk/233
    TPTM_CLOCK_DIV_234,                ///< Count_clock = cpu_clk/234
    TPTM_CLOCK_DIV_235,                ///< Count_clock = cpu_clk/235
    TPTM_CLOCK_DIV_236,                ///< Count_clock = cpu_clk/236
    TPTM_CLOCK_DIV_237,                ///< Count_clock = cpu_clk/237
    TPTM_CLOCK_DIV_238,                ///< Count_clock = cpu_clk/238
    TPTM_CLOCK_DIV_239,                ///< Count_clock = cpu_clk/239
    TPTM_CLOCK_DIV_240,                ///< Count_clock = cpu_clk/240
    TPTM_CLOCK_DIV_241,                ///< Count_clock = cpu_clk/241
    TPTM_CLOCK_DIV_242,                ///< Count_clock = cpu_clk/242
    TPTM_CLOCK_DIV_243,                ///< Count_clock = cpu_clk/243
    TPTM_CLOCK_DIV_244,                ///< Count_clock = cpu_clk/244
    TPTM_CLOCK_DIV_245,                ///< Count_clock = cpu_clk/245
    TPTM_CLOCK_DIV_246,                ///< Count_clock = cpu_clk/246
    TPTM_CLOCK_DIV_247,                ///< Count_clock = cpu_clk/247
    TPTM_CLOCK_DIV_248,                ///< Count_clock = cpu_clk/248
    TPTM_CLOCK_DIV_249,                ///< Count_clock = cpu_clk/249
    TPTM_CLOCK_DIV_250,                ///< Count_clock = cpu_clk/250
    TPTM_CLOCK_DIV_251,                ///< Count_clock = cpu_clk/251
    TPTM_CLOCK_DIV_252,                ///< Count_clock = cpu_clk/252
    TPTM_CLOCK_DIV_253,                ///< Count_clock = cpu_clk/253
    TPTM_CLOCK_DIV_254,                ///< Count_clock = cpu_clk/254
    TPTM_CLOCK_DIV_255,                ///< Count_clock = cpu_clk/255
    TPTM_CLOCK_DIV_256,                ///< Count_clock = cpu_clk/256
} tptm_clock_div_t;

typedef struct st_tptm_pe_irq_cfg
{
    IRQn_Type cv0_irq;                 ///< TPTM up timer interrupt for PEn with comparison value 0.
    IRQn_Type cv1_irq;                 ///< TPTM up timer interrupt for PEn with comparison value 1.
    IRQn_Type cv2_irq;                 ///< TPTM up timer interrupt for PEn with comparison value 2.
    IRQn_Type cv3_irq;                 ///< TPTM up timer interrupt for PEn with comparison value 3.
    uint8_t   cv0_ipl;                 ///< Interrupt priority level for TPTM up timer interrupt for PEn with comparison value 0.
    uint8_t   cv1_ipl;                 ///< Interrupt priority level for TPTM up timer interrupt for PEn with comparison value 1.
    uint8_t   cv2_ipl;                 ///< Interrupt priority level for TPTM up timer interrupt for PEn with comparison value 2.
    uint8_t   cv3_ipl;                 ///< Interrupt priority level for TPTM up timer interrupt for PEn with comparison value 3.
} tptm_pe_irq_cfg_t;

/** Channel control block. DO NOT INITIALIZE. Initialization occurs when @ref tptm_api_t::open is called. */
typedef struct st_tptm_instance_ctrl
{
    uint32_t           open;                           ///< Whether or not channel is open.
    const tptm_cfg_t * p_cfg;                          ///< Pointer to initial configurations.
    R_TPTM_Type      * p_reg;                          ///< Base register for this channel.
    R_INTIF_Type     * p_reg_tmtpsel;                  ///< Base address for TPTMSEL register.
    void (* p_callback)(tptm_callback_args_t * p_arg); ///< Pointer to callback.
    tptm_callback_args_t * p_callback_memory;          ///< Pointer to pre-allocated callback argument.
    void                 * p_context;                  ///< Pointer to context to be passed into callback function.
} tptm_instance_ctrl_t;

/** Optional TPTM extension data structure. */
typedef struct st_tptm_extended_cfg
{
    tptm_clock_div_t               clk_div;                     ///< Clock dividing setting.
    uint32_t                       counter_init_value;          ///< Set the counter initial value.
    uint32_t                       reload_counter_init_value;   ///< Set the reload counter initial value.
    bool                           interrupt_interval_timer;    ///< Interrupt enable bit of interval timer.
    bool                           enable_compare_value_0;      ///< Interrupt enable bit of up timer,compare value 0
    bool                           enable_compare_value_1;      ///< Interrupt enable bit of up timer,compare value 1
    bool                           enable_compare_value_2;      ///< Interrupt enable bit of up timer,compare value 2
    bool                           enable_compare_value_3;      ///< Interrupt enable bit of up timer,compare value 3
    tptm_trigger_select_up_timer_t trigger_select;              ///< Select source trigger for Up Timer
#if BSP_FEATURE_TPTM_INTERRUPT_UP_TIMER
    tptm_config_interrupt_up_timer_t config_interrupt_up_timer; ///< Config interrupt up timer.
#endif
    tptm_compare_value_t      compare_value_init;               ///< Compare value  for up timer
    tptm_use_global_channel_t global_channel;                   ///< global channel
    tptm_pe_irq_cfg_t         pe_irq_cfg[TPTM_PE_NUM];          ///< Config up timer for PEx
} tptm_extended_cfg_t;

/** @cond INC_HEADER_DEFS_SEC */
/** Filled in Interface API structure for this Instance. */
extern const tptm_api_t g_tptm_on_tptm;

/** @endcond */

/***********************************************************************************************************************
 * Public APIs
 **********************************************************************************************************************/
fsp_err_t R_TPTM_Open(tptm_ctrl_t * const p_ctrl, tptm_cfg_t const * const p_cfg);
fsp_err_t R_TPTM_Close(tptm_ctrl_t * const p_ctrl);
fsp_err_t R_TPTM_Start(tptm_ctrl_t * const p_ctrl);
fsp_err_t R_TPTM_Restart(tptm_ctrl_t * const p_ctrl);
fsp_err_t R_TPTM_Stop(tptm_ctrl_t * const p_ctrl);
fsp_err_t R_TPTM_CounterSet(tptm_ctrl_t * const p_ctrl, uint32_t counter_value);
fsp_err_t R_TPTM_CompareMatchSet(tptm_ctrl_t * const p_ctrl, tptm_compare_value_t compare_value);
fsp_err_t R_TPTM_ReloadCounterSet(tptm_ctrl_t * const p_ctrl, uint32_t reload_counter_value);
fsp_err_t R_TPTM_ClearFlagInterrupt(tptm_ctrl_t * const p_ctrl);
fsp_err_t R_TPTM_StatusGet(tptm_ctrl_t * const p_ctrl, tptm_status_t * const p_status);
fsp_err_t R_TPTM_CallbackSet(tptm_ctrl_t * const          p_ctrl,
                             void (                     * p_callback)(tptm_callback_args_t * p_args),
                             void * const                 p_context,
                             tptm_callback_args_t * const p_callback_memory);

/*******************************************************************************************************************//**
 * @} (end defgroup TPTM)
 **********************************************************************************************************************/

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */

FSP_FOOTER

#endif                                 /* R_TPTM_H */
