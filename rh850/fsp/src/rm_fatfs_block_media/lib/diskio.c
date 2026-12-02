/*
* Copyright (c) 2025 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

/*-----------------------------------------------------------------------*/

/* Low level disk I/O module for FatFs     (C)ChaN, 2019                 */
/*-----------------------------------------------------------------------*/
/* This module bridges FatFS disk I/O calls to the block_media_api_t     */
/* interface through the rm_fatfs_block_media drive registry.            */
/*-----------------------------------------------------------------------*/

#include "diskio.h"                    /* Declarations of disk functions */
#include <string.h>

/*-----------------------------------------------------------------------*/
/* External function - provided by rm_fatfs_block_media.c                */
/*-----------------------------------------------------------------------*/

/** Retrieve the fatfs_block_media instance control block for a given physical drive number */
extern fatfs_block_media_instance_ctrl_t * rm_fatfs_block_media_get_ctrl(uint8_t drive_number);

#if FF_MULTI_PARTITION

/* Define the default volume-to-partition mapping.
 * This maps logical drives to physical drives and partitions.
 * Can be overridden by the application if needed. */
PARTITION VolToPart[FF_VOLUMES] =
{
    {0, 0},                            /* "0:" -> Physical drive 0, auto-detect partition */
    {1, 0},                            /* "1:" -> Physical drive 1, auto-detect partition */
};
#endif

/*-----------------------------------------------------------------------*/
/* Get Drive Status                                                      */
/*-----------------------------------------------------------------------*/

DSTATUS disk_status (BYTE pdrv         /* Physical drive number to identify the drive */
                     )
{
    fatfs_block_media_instance_ctrl_t * p_ctrl = rm_fatfs_block_media_get_ctrl(pdrv);

    if (NULL == p_ctrl)
    {
        return STA_NOINIT;
    }

    block_media_instance_t const * p_block_media = p_ctrl->p_block_media;
    block_media_status_t           status;

    fsp_err_t err = p_block_media->p_api->statusGet(p_block_media->p_ctrl, &status);
    if (FSP_SUCCESS != err)
    {
        return STA_NOINIT;
    }

    DSTATUS result = 0;
    if (!status.initialized)
    {
        result |= STA_NOINIT;
    }

    return result;
}

/*-----------------------------------------------------------------------*/
/* Initialize a Drive                                                    */
/*-----------------------------------------------------------------------*/

DSTATUS disk_initialize (BYTE pdrv     /* Physical drive number to identify the drive */
                         )
{
    fatfs_block_media_instance_ctrl_t * p_ctrl = rm_fatfs_block_media_get_ctrl(pdrv);

    if (NULL == p_ctrl)
    {
        return STA_NOINIT;
    }

    block_media_instance_t const * p_block_media = p_ctrl->p_block_media;

    fsp_err_t err = p_block_media->p_api->mediaInit(p_block_media->p_ctrl);

    return (FSP_SUCCESS == err) ? 0 : STA_NOINIT;
}

/*-----------------------------------------------------------------------*/
/* Read Sector(s)                                                        */
/*-----------------------------------------------------------------------*/

DRESULT disk_read (BYTE   pdrv,        /* Physical drive number to identify the drive */
                   BYTE * buff,        /* Data buffer to store read data */
                   LBA_t  sector,      /* Start sector in LBA */
                   UINT   count        /* Number of sectors to read */
                   )
{
    fatfs_block_media_instance_ctrl_t * p_ctrl = rm_fatfs_block_media_get_ctrl(pdrv);

    if (NULL == p_ctrl)
    {
        return RES_PARERR;
    }

    block_media_instance_t const * p_block_media = p_ctrl->p_block_media;

    fsp_err_t err = p_block_media->p_api->read(p_block_media->p_ctrl, buff, (uint32_t) sector, (uint32_t) count);

    return (FSP_SUCCESS == err) ? RES_OK : RES_ERROR;
}

/*-----------------------------------------------------------------------*/
/* Write Sector(s)                                                       */
/*-----------------------------------------------------------------------*/

#if FF_FS_READONLY == 0

DRESULT disk_write (BYTE         pdrv,   /* Physical drive number to identify the drive */
                    const BYTE * buff,   /* Data to be written */
                    LBA_t        sector, /* Start sector in LBA */
                    UINT         count   /* Number of sectors to write */
                    )
{
    fatfs_block_media_instance_ctrl_t * p_ctrl = rm_fatfs_block_media_get_ctrl(pdrv);

    if (NULL == p_ctrl)
    {
        return RES_PARERR;
    }

    block_media_instance_t const * p_block_media = p_ctrl->p_block_media;

    fsp_err_t err =
        p_block_media->p_api->write(p_block_media->p_ctrl, (uint8_t const *) buff, (uint32_t) sector, (uint32_t) count);

    return (FSP_SUCCESS == err) ? RES_OK : RES_ERROR;
}

#endif

/*-----------------------------------------------------------------------*/
/* Miscellaneous Functions                                               */
/*-----------------------------------------------------------------------*/

DRESULT disk_ioctl (uint8_t pdrv,      /* Physical drive number (0..) */
                    uint8_t cmd,       /* Control code */
                    void  * buff       /* Buffer to send/receive control data */
                    )
{
    fatfs_block_media_instance_ctrl_t * p_ctrl = rm_fatfs_block_media_get_ctrl(pdrv);

    if (NULL == p_ctrl)
    {
        return RES_PARERR;
    }

    block_media_instance_t const * p_block_media = p_ctrl->p_block_media;

    switch (cmd)
    {
        /* Make sure that no pending write process */
        case CTRL_SYNC:
        {
            /* Block media API operations are synchronous (blocking) - nothing to wait for */
            return RES_OK;
        }

        /* Get number of sectors on the disk */
        case GET_SECTOR_COUNT:
        {
            block_media_info_t info;
            fsp_err_t          err = p_block_media->p_api->infoGet(p_block_media->p_ctrl, &info);
            if (FSP_SUCCESS != err)
            {
                return RES_ERROR;
            }

            *(LBA_t *) buff = (LBA_t) info.num_sectors;

            return RES_OK;
        }

        /* Get sector size (for multiple sector size) */
        case GET_SECTOR_SIZE:
        {
            block_media_info_t info;
            fsp_err_t          err = p_block_media->p_api->infoGet(p_block_media->p_ctrl, &info);
            if (FSP_SUCCESS != err)
            {
                return RES_ERROR;
            }

            *(WORD *) buff = (WORD) info.sector_size_bytes;

            return RES_OK;
        }

        /* Get erase block size in unit of sector */
        case GET_BLOCK_SIZE:
        {
            block_media_info_t info;
            fsp_err_t          err = p_block_media->p_api->infoGet(p_block_media->p_ctrl, &info);
            if (FSP_SUCCESS != err)
            {
                return RES_ERROR;
            }

            /* Block size = sector size / minimum FatFS sector size (typically 512) */
            *(uint32_t *) buff = info.sector_size_bytes / FF_MIN_SS;

            return RES_OK;
        }

        default:

            return RES_PARERR;
    }
}

DWORD get_fattime (void)
{
    return 0;
}
