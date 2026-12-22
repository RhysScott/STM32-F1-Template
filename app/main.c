#include "stm32f10x.h"
#include "stdio.h"

#include "delay.h"
#include "led.h"
#include "usart.h"
#include "sdcard.h"

#include "ff.h"

/* f_mkfs 工作缓冲区（FATFS 要求至少 512 字节） */
static uint8_t fs_work[1024];

static void show_result(const char *step, FRESULT fr)
{
    BSP_UART_Printf((char *)"%s: %d\r\n", (char *)step, (int)fr);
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

    BSP_UART_Printf((char *)"\r\n=== FatFs SD card test ===\r\n");

    /* 1. 挂载（disk_initialize 会在此调用 SD_Init） */
    fr = f_mount(&fs, (TCHAR *)"0:", 1);
    show_result("f_mount", fr);

    /* 2. 未格式化则格式化 */
    if (fr == FR_NO_FILESYSTEM) {
        fr = f_mkfs((TCHAR *)"0:", NULL, fs_work, sizeof(fs_work));
        show_result("f_mkfs", fr);
        if (fr == FR_OK) {
            f_mount(NULL, (TCHAR *)"0:", 1);
            fr = f_mount(&fs, (TCHAR *)"0:", 1);
            show_result("remount", fr);
        }
    }

    if (fr != FR_OK) {
        BSP_UART_Printf((char *)"SD/FATFS init failed, halt.\r\n");
        while (1) {
            LED_Toggle();
            Delay_ms(200);
        }
    }

    /* 3. 写文件 */
    fr = f_open(&file, "TEST.TXT", FA_CREATE_ALWAYS | FA_WRITE);
    show_result("f_open(write)", fr);
    if (fr == FR_OK) {
        fr = f_write(&file, wbuf, sizeof(wbuf) - 1, &bw);
        show_result("f_write", fr);
        f_close(&file);
    }

    /* 4. 读回并打印 */
    fr = f_open(&file, "TEST.TXT", FA_READ);
    show_result("f_open(read)", fr);
    if (fr == FR_OK) {
        fr = f_read(&file, rbuf, sizeof(rbuf) - 1, &br);
        show_result("f_read", fr);
        rbuf[br] = '\0';
        BSP_UART_Printf((char *)"read back: %s\r\n", rbuf);
        f_close(&file);
    }

    LED_On();

    while (1) {
    }
}
