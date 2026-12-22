#ifndef __SDCARD_H
#define __SDCARD_H

#include "stm32f10x.h"

/* ==================== 硬件配置 ==================== */
/* 使用 SPI1：SCK=PA5  MISO=PA6  MOSI=PA7  CS=PA4 */
#define SD_SPI                  SPI1
#define SD_SPI_CLK              RCC_APB2Periph_SPI1
#define SD_GPIO_CLK             RCC_APB2Periph_GPIOA
#define SD_GPIO_PORT            GPIOA
#define SD_PIN_SCK              GPIO_Pin_5
#define SD_PIN_MISO             GPIO_Pin_6
#define SD_PIN_MOSI             GPIO_Pin_7
#define SD_PIN_CS               GPIO_Pin_4

/* 片选：低电平选中 */
#define SD_CS_SELECT()          GPIO_ResetBits(SD_GPIO_PORT, SD_PIN_CS)
#define SD_CS_DESELECT()        GPIO_SetBits(SD_GPIO_PORT, SD_PIN_CS)

/* SPI 时钟分频：初始化阶段用低速，初始化完成后切高速 */
#define SD_SPI_PRESCALER_INIT   SPI_BaudRatePrescaler_256   /* ~281kHz @72MHz */
#define SD_SPI_PRESCALER_FAST   SPI_BaudRatePrescaler_4     /* ~18MHz  @72MHz */

/* ==================== 卡类型 ==================== */
typedef enum {
    SD_TYPE_NONE   = 0,     /* 未初始化 / 无卡 */
    SD_TYPE_SDSC_V1 = 1,    /* SDSC 1.x */
    SD_TYPE_SDSC_V2 = 2,    /* SDSC 2.x（字节寻址）*/
    SD_TYPE_SDHC    = 4     /* SDHC/SDXC（块寻址）*/
} SD_Type;

/* ==================== 错误码 ==================== */
#define SD_OK               0
#define SD_ERR_INIT         1   /* 初始化失败 */
#define SD_ERR_TIMEOUT      2   /* 超时 */
#define SD_ERR_CRC          3   /* CRC 校验失败 */
#define SD_ERR_READ         4   /* 读失败 */
#define SD_ERR_WRITE        5   /* 写失败 */
#define SD_ERR_ADDR         6   /* 地址越界 */
#define SD_ERR_NOCARD       7   /* 无卡 */

/* ==================== 初始化诊断 ==================== */
/* 初始化失败阶段：定位卡在哪一步 */
#define SD_STG_IDLE       1   /* CMD0 未进入 idle */
#define SD_STG_ACMD41     2   /* CMD55/ACMD41 卡未就绪 */
#define SD_STG_OCR        3   /* CMD58 读 OCR 失败 */
#define SD_STG_BLOCKLEN   4   /* CMD16 设置块长失败 */
#define SD_STG_CSD        5   /* CMD9 读 CSD/扇区数失败 */

/* ==================== API ==================== */
uint8_t  SD_Init(void);                                  /* 返回 SD_OK 或错误码 */
SD_Type  SD_GetType(void);                               /* 获取当前卡类型 */
uint32_t SD_GetSectorCount(void);                        /* 扇区总数（512B/扇区）*/
uint8_t  SD_IsReady(void);                               /* 1=就绪 */

uint8_t  SD_ReadBlock(uint8_t *buf, uint32_t sector, uint8_t count);
uint8_t  SD_WriteBlock(const uint8_t *buf, uint32_t sector, uint8_t count);

/* 诊断接口 */
uint8_t  SD_GetInitStage(void);   /* 失败阶段 SD_STG_*；0=初始化成功 */
uint8_t  SD_GetLastR1(void);      /* 最近一次命令的 R1（0xFF=超时无响应）*/
uint32_t SD_GetPCLK2(void);       /* 实际系统时钟(Hz)，用于确认 HSE 是否起振 */

#endif
