;/*
; * Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
; *
; * SPDX-License-Identifier: BSD-3-Clause
; */

;-----------------------------------------------------------------------------------------------------------------------
;  Includes   <System Includes> , "Project Includes"
;-----------------------------------------------------------------------------------------------------------------------
    $include "memory_regions.inc"

;-----------------------------------------------------------------------------------------------------------------------
;  Macro definitions (Define MACRO as 0 if it is not already)
;-----------------------------------------------------------------------------------------------------------------------
    ; Local RAM
    $ifndef LOCAL_RAM_SELF_LENGTH
      LOCAL_RAM_SELF_LENGTH             .set 0
    $endif
    $ifndef LOCAL_RAM_SELF_CPU6_LENGTH
      LOCAL_RAM_SELF_CPU6_LENGTH        .set 0
    $endif

    ; Cluster RAM
    $ifndef CLUSTER_RAM_0_LENGTH
      CLUSTER_RAM_0_LENGTH              .set 0
    $endif
    $ifndef CLUSTER_RAM_1_LENGTH
      CLUSTER_RAM_1_LENGTH              .set 0
    $endif
    $ifndef CLUSTER_RAM_2_LENGTH
      CLUSTER_RAM_2_LENGTH              .set 0
    $endif
    $ifndef CLUSTER_RAM_3_LENGTH
      CLUSTER_RAM_3_LENGTH              .set 0
    $endif

;-----------------------------------------------------------------------------------------------------------------------
; define memory resource usage labels for interrogation by FSP tooling
; these labels must have format __ddsc_<resourceName>_(START|END)

; the section names must match those specified in the generated memory_regions.sub file

; this content should be provided as a CMSIS component file by the
; fsp_common component with a <require Tcompiler="Renesas"/> condition
;-----------------------------------------------------------------------------------------------------------------------
;-----------------------------------------------------------------------------------------------------------------------
; Code Flash
;
; The bank-specific labels are aliases of the generic Code Flash START and END labels.
; Only labels corresponding to the selected memory mode and selected bank are exported.
;
; BSP_MEMORY_TYPE:
;   0: Single Map Mode
;   Other values: Double Map Mode
;
; BSP_SINGLE_BANK_SEL:
;   0: Bank A
;   1: Bank B
;   2: Bank C
;   3: Bank D
;   4: Bank E
;   5: Bank F
;   6: Bank G
;   7: Bank H
;
; BSP_DOUBLE_BANK_SEL:
;   0: Valid Bank AB
;   1: Valid Bank CD
;   2: Valid Bank EF
;   3: Valid Bank GH
;-----------------------------------------------------------------------------------------------------------------------

ddsc_CODE_FLASH_START .dseg
.align 512
.public __ddsc_CODE_FLASH_START
__ddsc_CODE_FLASH_START:

;-----------------------------------------------------------------------------------------------------------------------
; Code Flash START labels for Single Map Mode
;-----------------------------------------------------------------------------------------------------------------------

$if (BSP_MEMORY_TYPE == 0)
$if (BSP_SINGLE_BANK_SEL == 0)
.public __ddsc_CODE_FLASH_SINGLE_MODE_BANK_A_START
__ddsc_CODE_FLASH_SINGLE_MODE_BANK_A_START:
$endif

$if (BSP_SINGLE_BANK_SEL == 1)
.public __ddsc_CODE_FLASH_SINGLE_MODE_BANK_B_START
__ddsc_CODE_FLASH_SINGLE_MODE_BANK_B_START:
$endif

$if (BSP_SINGLE_BANK_SEL == 2)
.public __ddsc_CODE_FLASH_SINGLE_MODE_BANK_C_START
__ddsc_CODE_FLASH_SINGLE_MODE_BANK_C_START:
$endif

$if (BSP_SINGLE_BANK_SEL == 3)
.public __ddsc_CODE_FLASH_SINGLE_MODE_BANK_D_START
__ddsc_CODE_FLASH_SINGLE_MODE_BANK_D_START:
$endif

$if (BSP_SINGLE_BANK_SEL == 4)
.public __ddsc_CODE_FLASH_SINGLE_MODE_BANK_E_START
__ddsc_CODE_FLASH_SINGLE_MODE_BANK_E_START:
$endif

$if (BSP_SINGLE_BANK_SEL == 5)
.public __ddsc_CODE_FLASH_SINGLE_MODE_BANK_F_START
__ddsc_CODE_FLASH_SINGLE_MODE_BANK_F_START:
$endif

$if (BSP_SINGLE_BANK_SEL == 6)
.public __ddsc_CODE_FLASH_SINGLE_MODE_BANK_G_START
__ddsc_CODE_FLASH_SINGLE_MODE_BANK_G_START:
$endif

$if (BSP_SINGLE_BANK_SEL == 7)
.public __ddsc_CODE_FLASH_SINGLE_MODE_BANK_H_START
__ddsc_CODE_FLASH_SINGLE_MODE_BANK_H_START:
$endif
$endif

;-----------------------------------------------------------------------------------------------------------------------
; Code Flash START labels for Double Map Mode
;-----------------------------------------------------------------------------------------------------------------------

$if (BSP_MEMORY_TYPE != 0)
$if (BSP_DOUBLE_BANK_SEL == 0)
.public __ddsc_CODE_FLASH_DOUBLE_MODE_VALID_BANK_AB_START
__ddsc_CODE_FLASH_DOUBLE_MODE_VALID_BANK_AB_START:
$endif

$if (BSP_DOUBLE_BANK_SEL == 1)
.public __ddsc_CODE_FLASH_DOUBLE_MODE_VALID_BANK_CD_START
__ddsc_CODE_FLASH_DOUBLE_MODE_VALID_BANK_CD_START:
$endif

$if (BSP_DOUBLE_BANK_SEL == 2)
.public __ddsc_CODE_FLASH_DOUBLE_MODE_VALID_BANK_EF_START
__ddsc_CODE_FLASH_DOUBLE_MODE_VALID_BANK_EF_START:
$endif

$if (BSP_DOUBLE_BANK_SEL == 3)
.public __ddsc_CODE_FLASH_DOUBLE_MODE_VALID_BANK_GH_START
__ddsc_CODE_FLASH_DOUBLE_MODE_VALID_BANK_GH_START:
$endif
$endif

;-----------------------------------------------------------------------------------------------------------------------
; Code Flash END labels
;-----------------------------------------------------------------------------------------------------------------------

ddsc_CODE_FLASH_END .dseg
.public __ddsc_CODE_FLASH_END
__ddsc_CODE_FLASH_END:

;-----------------------------------------------------------------------------------------------------------------------
; Code Flash END labels for Single Map Mode
;-----------------------------------------------------------------------------------------------------------------------

$if (BSP_MEMORY_TYPE == 0)
$if (BSP_SINGLE_BANK_SEL == 0)
.public __ddsc_CODE_FLASH_SINGLE_MODE_BANK_A_END
__ddsc_CODE_FLASH_SINGLE_MODE_BANK_A_END:
$endif

$if (BSP_SINGLE_BANK_SEL == 1)
.public __ddsc_CODE_FLASH_SINGLE_MODE_BANK_B_END
__ddsc_CODE_FLASH_SINGLE_MODE_BANK_B_END:
$endif

$if (BSP_SINGLE_BANK_SEL == 2)
.public __ddsc_CODE_FLASH_SINGLE_MODE_BANK_C_END
__ddsc_CODE_FLASH_SINGLE_MODE_BANK_C_END:
$endif

$if (BSP_SINGLE_BANK_SEL == 3)
.public __ddsc_CODE_FLASH_SINGLE_MODE_BANK_D_END
__ddsc_CODE_FLASH_SINGLE_MODE_BANK_D_END:
$endif

$if (BSP_SINGLE_BANK_SEL == 4)
.public __ddsc_CODE_FLASH_SINGLE_MODE_BANK_E_END
__ddsc_CODE_FLASH_SINGLE_MODE_BANK_E_END:
$endif

$if (BSP_SINGLE_BANK_SEL == 5)
.public __ddsc_CODE_FLASH_SINGLE_MODE_BANK_F_END
__ddsc_CODE_FLASH_SINGLE_MODE_BANK_F_END:
$endif

$if (BSP_SINGLE_BANK_SEL == 6)
.public __ddsc_CODE_FLASH_SINGLE_MODE_BANK_G_END
__ddsc_CODE_FLASH_SINGLE_MODE_BANK_G_END:
$endif

$if (BSP_SINGLE_BANK_SEL == 7)
.public __ddsc_CODE_FLASH_SINGLE_MODE_BANK_H_END
__ddsc_CODE_FLASH_SINGLE_MODE_BANK_H_END:
$endif
$endif

;-----------------------------------------------------------------------------------------------------------------------
; Code Flash END labels for Double Map Mode
;-----------------------------------------------------------------------------------------------------------------------

$if (BSP_MEMORY_TYPE != 0)
$if (BSP_DOUBLE_BANK_SEL == 0)
.public __ddsc_CODE_FLASH_DOUBLE_MODE_VALID_BANK_AB_END
__ddsc_CODE_FLASH_DOUBLE_MODE_VALID_BANK_AB_END:
$endif

$if (BSP_DOUBLE_BANK_SEL == 1)
.public __ddsc_CODE_FLASH_DOUBLE_MODE_VALID_BANK_CD_END
__ddsc_CODE_FLASH_DOUBLE_MODE_VALID_BANK_CD_END:
$endif

$if (BSP_DOUBLE_BANK_SEL == 2)
.public __ddsc_CODE_FLASH_DOUBLE_MODE_VALID_BANK_EF_END
__ddsc_CODE_FLASH_DOUBLE_MODE_VALID_BANK_EF_END:
$endif

$if (BSP_DOUBLE_BANK_SEL == 3)
.public __ddsc_CODE_FLASH_DOUBLE_MODE_VALID_BANK_GH_END
__ddsc_CODE_FLASH_DOUBLE_MODE_VALID_BANK_GH_END:
$endif
$endif

$if (LOCAL_RAM_SELF_LENGTH != 0)
ddsc_LOCAL_RAM_SELF_START .dseg
.public __ddsc_LOCAL_RAM_SELF_START
__ddsc_LOCAL_RAM_SELF_START:

ddsc_LOCAL_RAM_SELF_END .dseg
.public __ddsc_LOCAL_RAM_SELF_END
__ddsc_LOCAL_RAM_SELF_END:
$endif

$if (CLUSTER_RAM_0_LENGTH != 0)
ddsc_CLUSTER_RAM_0_START .dseg
.public __ddsc_CLUSTER_RAM_0_START
__ddsc_CLUSTER_RAM_0_START:

ddsc_CLUSTER_RAM_0_END .dseg
.public __ddsc_CLUSTER_RAM_0_END
__ddsc_CLUSTER_RAM_0_END:
$endif

$if (CLUSTER_RAM_1_LENGTH != 0)
ddsc_CLUSTER_RAM_1_START .dseg
.public __ddsc_CLUSTER_RAM_1_START
__ddsc_CLUSTER_RAM_1_START:

ddsc_CLUSTER_RAM_1_END .dseg
.public __ddsc_CLUSTER_RAM_1_END
__ddsc_CLUSTER_RAM_1_END:
$endif

$if (CLUSTER_RAM_2_LENGTH != 0)
ddsc_CLUSTER_RAM_2_START .dseg
.public __ddsc_CLUSTER_RAM_2_START
__ddsc_CLUSTER_RAM_2_START:

ddsc_CLUSTER_RAM_2_END .dseg
.public __ddsc_CLUSTER_RAM_2_END
__ddsc_CLUSTER_RAM_2_END:
$endif

$if (CLUSTER_RAM_3_LENGTH != 0)
ddsc_CLUSTER_RAM_3_START .dseg
.public __ddsc_CLUSTER_RAM_3_START
__ddsc_CLUSTER_RAM_3_START:

ddsc_CLUSTER_RAM_3_END .dseg
.public __ddsc_CLUSTER_RAM_3_END
__ddsc_CLUSTER_RAM_3_END:
$endif

ddsc_RETENTION_RAM_START .dseg
.public __ddsc_RETENTION_RAM_START
__ddsc_RETENTION_RAM_START:

ddsc_RETENTION_RAM_END .dseg
.public __ddsc_RETENTION_RAM_END
__ddsc_RETENTION_RAM_END:

$if (BSP_PE0_USED == 1)
ddsc_LOCAL_RAM_CPU0_START .dseg
.public __ddsc_LOCAL_RAM_CPU0_START
__ddsc_LOCAL_RAM_CPU0_START:

ddsc_LOCAL_RAM_CPU0_END .dseg
.public __ddsc_LOCAL_RAM_CPU0_END
__ddsc_LOCAL_RAM_CPU0_END:
$endif

$if (BSP_PE1_USED == 1)
ddsc_LOCAL_RAM_CPU1_START .dseg
.public __ddsc_LOCAL_RAM_CPU1_START
__ddsc_LOCAL_RAM_CPU1_START:

ddsc_LOCAL_RAM_CPU1_END .dseg
.public __ddsc_LOCAL_RAM_CPU1_END
__ddsc_LOCAL_RAM_CPU1_END:
$endif

$if (BSP_PE2_USED == 1)
ddsc_LOCAL_RAM_CPU2_START .dseg
.public __ddsc_LOCAL_RAM_CPU2_START
__ddsc_LOCAL_RAM_CPU2_START:

ddsc_LOCAL_RAM_CPU2_END .dseg
.public __ddsc_LOCAL_RAM_CPU2_END
__ddsc_LOCAL_RAM_CPU2_END:
$endif

$if (BSP_PE3_USED == 1)
ddsc_LOCAL_RAM_CPU3_START .dseg
.public __ddsc_LOCAL_RAM_CPU3_START
__ddsc_LOCAL_RAM_CPU3_START:

ddsc_LOCAL_RAM_CPU3_END .dseg
.public __ddsc_LOCAL_RAM_CPU3_END
__ddsc_LOCAL_RAM_CPU3_END:
$endif

$if (BSP_PE4_USED == 1)
ddsc_LOCAL_RAM_CPU4_START .dseg
.public __ddsc_LOCAL_RAM_CPU4_START
__ddsc_LOCAL_RAM_CPU4_START:

ddsc_LOCAL_RAM_CPU4_END .dseg
.public __ddsc_LOCAL_RAM_CPU4_END
__ddsc_LOCAL_RAM_CPU4_END:
$endif

$if (BSP_PE5_USED == 1)
ddsc_LOCAL_RAM_CPU5_START .dseg
.public __ddsc_LOCAL_RAM_CPU5_START
__ddsc_LOCAL_RAM_CPU5_START:

ddsc_LOCAL_RAM_CPU5_END .dseg
.public __ddsc_LOCAL_RAM_CPU5_END
__ddsc_LOCAL_RAM_CPU5_END:
$endif

$if (BSP_PE6_USED == 1)
ddsc_LOCAL_RAM_CPU6_START .dseg
.public __ddsc_LOCAL_RAM_CPU6_START
__ddsc_LOCAL_RAM_CPU6_START:

ddsc_LOCAL_RAM_CPU6_END .dseg
.public __ddsc_LOCAL_RAM_CPU6_END
__ddsc_LOCAL_RAM_CPU6_END:

$if (LOCAL_RAM_SELF_CPU6_LENGTH != 0)
ddsc_LOCAL_RAM_SELF_CPU6_START .dseg
.public __ddsc_LOCAL_RAM_SELF_CPU6_START
__ddsc_LOCAL_RAM_SELF_CPU6_START:

ddsc_LOCAL_RAM_SELF_CPU6_END .dseg
.public __ddsc_LOCAL_RAM_SELF_CPU6_END
__ddsc_LOCAL_RAM_SELF_CPU6_END:
$endif
$endif
