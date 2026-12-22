#include "stm32f10x.h"
#include "stdio.h"

#include "delay.h"
#include "led.h"
#include "usart.h"
#include "sdcard.h"
#include "ssd1306.h"

#include "ff.h"

/* f_mkfs 工作缓冲区（FatFs 要求至少 512 字节） */
static uint8_t fs_work[1024];

/* 状态汇总，供屏幕显示 */
static struct {
    const char *type;      /* 卡类型 */
    uint32_t    sectors;   /* 扇区数 */
    uint32_t    size_mb;   /* 容量(MB) */
    FRESULT     mount_fr;  /* 挂载结果 */
    FRESULT     write_fr;  /* 写结果 */
    FRESULT     read_fr;   /* 读结果 */
    uint8_t     done;      /* 测试完成标志 */
} sd_status;

static const char *sd_type_str(SD_Type t)
{
    switch (t) {
    case SD_TYPE_SDHC:    return "SDHC";
    case SD_TYPE_SDSC_V2: return "SDSCv2";
    case SD_TYPE_SDSC_V1: return "SDSCv1";
    default:              return "NONE";
    }
}

/** 把当前状态刷新到 OLED */
static void oled_show_status(void)
{
    SSD1306_ClearBuffer();

    SSD1306_Printf(0, 0,  SSD1306_WHITE, "== SD CARD STATUS ==");
    SSD1306_Printf(0, 10, SSD1306_WHITE, "Type : %s", sd_status.type);
    SSD1306_Printf(0, 20, SSD1306_WHITE, "Size : %lu MB", (unsigned long)sd_status.size_mb);

    if (!sd_status.done) {
        SSD1306_Printf(0, 30, SSD1306_WHITE, "Checking SD...");
        SSD1306_UpdateScreen();
        return;
    }

    SSD1306_Printf(0, 30, SSD1306_WHITE, "Mount: %s (%d)",
                   sd_status.mount_fr == FR_OK ? "OK" : "FAIL", sd_status.mount_fr);

    /* 挂载失败时显示诊断：阶段 + 最近 R1，便于定位 */
    if (sd_status.mount_fr != FR_OK) {
        SSD1306_Printf(0, 40, SSD1306_WHITE, "Stage: %d  R1:%02X",
                       SD_GetInitStage(), SD_GetLastR1());
        SSD1306_Printf(0, 50, SSD1306_WHITE, "CLK:%luMHz",
                       (unsigned long)(SD_GetPCLK2() / 1000000));
        SSD1306_UpdateScreen();
        return;
    }

    SSD1306_Printf(0, 40, SSD1306_WHITE, "Write: %s (%d)",
                   sd_status.write_fr == FR_OK ? "OK" : "FAIL", sd_status.write_fr);
    SSD1306_Printf(0, 50, SSD1306_WHITE, "Read : %s (%d)",
                   sd_status.read_fr == FR_OK ? "OK" : "FAIL", sd_status.read_fr);
    SSD1306_UpdateScreen();
}

int main(void)
{
    FATFS fs;
    FIL file;
    UINT bw, br;
    FRESULT fr;
    char wbuf[] = "Hello FatFs on STM32F103!";
    char rbuf[64] = {0};

    Delay_Init();
    BSP_UART_Init();
    LED_Init();
    SSD1306_Init();

    /* 初始状态：显示类型/容量(若可读)/Checking */
    sd_status.type = "NONE";
    sd_status.size_mb = 0;
    sd_status.done = 0;
    sd_status.mount_fr = FR_NOT_READY;
    sd_status.write_fr = FR_NOT_READY;
    sd_status.read_fr = FR_NOT_READY;
    oled_show_status();

    BSP_UART_Printf((char *)"\r\n=== FatFs SD card test ===\r\n");

    /* 1. 挂载（disk_initialize 会在此调用 SD_Init） */
    fr = f_mount(&fs, (TCHAR *)"0:", 1);
    BSP_UART_Printf((char *)"f_mount: %d\r\n", (int)fr);
    sd_status.mount_fr = fr;

    /* 2. 未格式化则格式化 */
    if (fr == FR_NO_FILESYSTEM) {
        fr = f_mkfs((TCHAR *)"0:", NULL, fs_work, sizeof(fs_work));
        BSP_UART_Printf((char *)"f_mkfs: %d\r\n", (int)fr);
        if (fr == FR_OK) {
            f_mount(NULL, (TCHAR *)"0:", 1);
            fr = f_mount(&fs, (TCHAR *)"0:", 1);
            sd_status.mount_fr = fr;
            BSP_UART_Printf((char *)"remount: %d\r\n", (int)fr);
        }
    }

    /* 无论成功失败，都读取卡类型/容量用于显示 */
    sd_status.type = sd_type_str(SD_GetType());
    sd_status.sectors = SD_GetSectorCount();
    sd_status.size_mb = sd_status.sectors / 2048;   /* 512B/扇区 → MB */

    if (fr != FR_OK) {
        BSP_UART_Printf((char *)"SD/FATFS init failed, halt.\r\n");
        BSP_UART_Printf((char *)"SD_Init stage=%d lastR1=0x%02X type=%d sect=%lu\r\n",
                        (int)SD_GetInitStage(), (int)SD_GetLastR1(),
                        (int)SD_GetType(), (unsigned long)SD_GetSectorCount());
        BSP_UART_Printf((char *)"SYSCLK=%lu Hz\r\n", (unsigned long)SD_GetPCLK2());
        sd_status.done = 1;
        oled_show_status();
        while (1) {
            LED_Toggle();
            Delay_ms(200);
        }
    }

    /* 3. 写文件 */
    fr = f_open(&file, "TEST.TXT", FA_CREATE_ALWAYS | FA_WRITE);
    BSP_UART_Printf((char *)"f_open(write): %d\r\n", (int)fr);
    if (fr == FR_OK) {
        fr = f_write(&file, wbuf, sizeof(wbuf) - 1, &bw);
        BSP_UART_Printf((char *)"f_write: %d\r\n", (int)fr);
        sd_status.write_fr = fr;
        f_close(&file);
    } else {
        sd_status.write_fr = fr;
    }

    /* 4. 读回 */
    fr = f_open(&file, "TEST.TXT", FA_READ);
    BSP_UART_Printf((char *)"f_open(read): %d\r\n", (int)fr);
    if (fr == FR_OK) {
        fr = f_read(&file, rbuf, sizeof(rbuf) - 1, &br);
        BSP_UART_Printf((char *)"f_read: %d\r\n", (int)fr);
        sd_status.read_fr = fr;
        rbuf[br] = '\0';
        BSP_UART_Printf((char *)"read back: %s\r\n", rbuf);
        f_close(&file);
    } else {
        sd_status.read_fr = fr;
    }

    sd_status.done = 1;
    oled_show_status();
    LED_On();

    while (1) {
    }
}
