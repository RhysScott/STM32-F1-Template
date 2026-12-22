/*-----------------------------------------------------------------------*/
/* Low level disk I/O module glue for STM32F1 + SD card (SPI)            */
/*-----------------------------------------------------------------------*/
/* 将 FatFs 的磁盘 I/O 接口对接到 bsp/sdcard 驱动。物理驱动器 0 = SD 卡。 */

#include "ff.h"
#include "diskio.h"
#include "sdcard.h"

/* 物理驱动器编号：本工程只有一个 SD 卡 */
#define DEV_SD          0

/* 静态初始化状态（DSTATUS 位） */
static volatile DSTATUS s_status = STA_NOINIT;

/*-----------------------------------------------------------------------*/
/* Get Drive Status                                                      */
/*-----------------------------------------------------------------------*/
DSTATUS disk_status(BYTE pdrv)
{
    if (pdrv != DEV_SD)
        return STA_NOINIT;

    if (!SD_IsReady())
        s_status |= STA_NOINIT;
    return s_status;
}

/*-----------------------------------------------------------------------*/
/* Initialize a Drive                                                    */
/*-----------------------------------------------------------------------*/
DSTATUS disk_initialize(BYTE pdrv)
{
    if (pdrv != DEV_SD)
        return STA_NOINIT;

    if (SD_Init() == SD_OK)
        s_status = 0;               /* 就绪，无写保护 */
    else
        s_status = STA_NOINIT | STA_NODISK;

    return s_status;
}

/*-----------------------------------------------------------------------*/
/* Read Sector(s)                                                        */
/*-----------------------------------------------------------------------*/
DRESULT disk_read(BYTE pdrv, BYTE *buff, LBA_t sector, UINT count)
{
    if (pdrv != DEV_SD)
        return RES_PARERR;
    if (s_status & STA_NOINIT)
        return RES_NOTRDY;

    return (SD_ReadBlock(buff, (uint32_t)sector, (uint8_t)count) == SD_OK)
           ? RES_OK : RES_ERROR;
}

/*-----------------------------------------------------------------------*/
/* Write Sector(s)                                                       */
/*-----------------------------------------------------------------------*/
#if FF_FS_READONLY == 0
DRESULT disk_write(BYTE pdrv, const BYTE *buff, LBA_t sector, UINT count)
{
    if (pdrv != DEV_SD)
        return RES_PARERR;
    if (s_status & STA_NOINIT)
        return RES_NOTRDY;

    return (SD_WriteBlock(buff, (uint32_t)sector, (uint8_t)count) == SD_OK)
           ? RES_OK : RES_ERROR;
}
#endif

/*-----------------------------------------------------------------------*/
/* Miscellaneous Functions                                               */
/*-----------------------------------------------------------------------*/
DRESULT disk_ioctl(BYTE pdrv, BYTE cmd, void *buff)
{
    DRESULT res = RES_PARERR;

    if (pdrv != DEV_SD)
        return RES_PARERR;
    if (s_status & STA_NOINIT)
        return RES_NOTRDY;

    switch (cmd) {
    case CTRL_SYNC:
        /* SD 卡写入为同步完成，无需额外操作 */
        res = RES_OK;
        break;

    case GET_SECTOR_COUNT:
        *(LBA_t *)buff = (LBA_t)SD_GetSectorCount();
        res = RES_OK;
        break;

    case GET_SECTOR_SIZE:
        *(WORD *)buff = 512;
        res = RES_OK;
        break;

    case GET_BLOCK_SIZE:
        /* 擦除块大小：SD 卡对 FatFs 仅用于 mkfs 对齐，给 1 扇区即可 */
        *(DWORD *)buff = 1;
        res = RES_OK;
        break;

    default:
        res = RES_PARERR;
        break;
    }
    return res;
}

/*-----------------------------------------------------------------------*/
/* Get current time for file timestamp                                   */
/*-----------------------------------------------------------------------*/
#if !FF_FS_NORTC
DWORD get_fattime(void)
{
    /* 本工程无 RTC，返回一个固定时间戳：
       2026-01-01 00:00:00 → ((2026-1980)<<25)|(1<<21)|(1<<16)|(0<<11)|(0<<5)|(0/2) */
    return ((DWORD)(2026 - 1980) << 25) |
           ((DWORD)1 << 21) |
           ((DWORD)1 << 16) |
           ((DWORD)0 << 11) |
           ((DWORD)0 << 5) |
           (DWORD)(0 / 2);
}
#endif
