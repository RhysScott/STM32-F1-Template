#include "sdcard.h"
#include "delay.h"

extern uint32_t SystemCoreClock;
void SystemCoreClockUpdate(void);

/* ==================== 内部宏 ==================== */
#define SD_DUMMY_BYTE           0xFF
#define SD_BLOCK_SIZE           512
#define SD_MAX_RETRY            2000
#define SD_CMD_RETRY            100
#define SD_WRITE_RETRY          500
/* 卡的写编程 busy 可持续数毫秒；18MHz 下 100000 字节约 44ms */
#define SD_WRITE_BUSY_TIMEOUT   100000

/* R1 响应位 */
#define R1_IDLE_STATE           0x01
#define R1_ERASE_RESET          0x02
#define R1_ILLEGAL_CMD          0x04
#define R1_CRC_ERROR            0x08
#define R1_ERASE_SEQ_ERROR      0x10
#define R1_ADDRESS_ERROR        0x20
#define R1_PARAMETER_ERROR      0x40

/* SD 命令 */
#define CMD0_GO_IDLE_STATE      0
#define CMD1_SEND_OP_COND       1
#define CMD8_SEND_IF_COND       8
#define CMD9_SEND_CSD           9
#define CMD12_STOP_TRANSMISSION 12
#define CMD16_SET_BLOCKLEN      16
#define CMD17_READ_SINGLE       17
#define CMD18_READ_MULTIPLE     18
#define CMD24_WRITE_SINGLE      24
#define CMD25_WRITE_MULTIPLE    25
#define CMD55_APP_CMD           55
#define CMD58_READ_OCR          58
#define ACMD41_SD_SEND_OP_COND  41

/* ==================== 内部状态 ==================== */
static SD_Type  s_card_type = SD_TYPE_NONE;
static uint32_t s_sector_count = 0;
static uint8_t  s_initialized = 0;

/* 诊断 */
static uint8_t  s_init_stage = 0;    /* 失败阶段 SD_STG_*，0=成功 */
static uint8_t  s_last_r1 = 0xFF;    /* 最近一次命令 R1 */

/* ==================== 底层 SPI ==================== */

/** 切换 SPI 时钟速率 */
static void SD_SPI_SetSpeed(uint16_t prescaler)
{
    SPI_InitTypeDef spi;

    SPI_Cmd(SD_SPI, DISABLE);
    spi.SPI_Direction = SPI_Direction_2Lines_FullDuplex;
    spi.SPI_Mode = SPI_Mode_Master;
    spi.SPI_DataSize = SPI_DataSize_8b;
    spi.SPI_CPOL = SPI_CPOL_Low;        /* Mode 0 */
    spi.SPI_CPHA = SPI_CPHA_1Edge;
    spi.SPI_NSS = SPI_NSS_Soft;
    spi.SPI_BaudRatePrescaler = prescaler;
    spi.SPI_FirstBit = SPI_FirstBit_MSB;
    spi.SPI_CRCPolynomial = 7;
    SPI_Init(SD_SPI, &spi);
    SPI_Cmd(SD_SPI, ENABLE);
}

/** SPI 收发一个字节（全双工） */
static uint8_t SD_SPI_Byte(uint8_t tx)
{
    while (SPI_I2S_GetFlagStatus(SD_SPI, SPI_I2S_FLAG_TXE) == RESET)
        ;
    SPI_I2S_SendData(SD_SPI, tx);
    while (SPI_I2S_GetFlagStatus(SD_SPI, SPI_I2S_FLAG_RXNE) == RESET)
        ;
    return (uint8_t)SPI_I2S_ReceiveData(SD_SPI);
}

/** 连续发送哑字节，维持时钟 */
static void SD_SPI_DummyClocks(uint16_t n)
{
    while (n--)
        SD_SPI_Byte(SD_DUMMY_BYTE);
}

/** 等待从机返回非 0xFF 字节，返回 0=超时 */
static uint8_t SD_SPI_ReadByteTimeout(uint16_t timeout, uint8_t *out)
{
    uint8_t r;
    while (timeout--) {
        r = SD_SPI_Byte(SD_DUMMY_BYTE);
        if (r != 0xFF) {
            *out = r;
            return 1;
        }
    }
    return 0;
}

/** 等待卡释放（返回 0xFF） */
static uint8_t SD_SPI_WaitReady(uint32_t timeout)
{
    uint8_t r;
    while (timeout--) {
        r = SD_SPI_Byte(SD_DUMMY_BYTE);
        if (r == 0xFF)
            return 1;
    }
    return 0;
}

/* 说明：CMD0 的 CRC=0x95、CMD8 的 CRC=0x87 为标准固定值（含停止位），
   其余命令在卡上电后默认关闭 CRC 检测，故发送 0xFF 即可。 */

/** 发送命令帧（6 字节：命令+4 参数+CRC） */
static void SD_SendCmdFrame(uint8_t cmd, uint32_t arg, uint8_t crc)
{
    SD_SPI_Byte(0x40 | cmd);
    SD_SPI_Byte((uint8_t)(arg >> 24));
    SD_SPI_Byte((uint8_t)(arg >> 16));
    SD_SPI_Byte((uint8_t)(arg >> 8));
    SD_SPI_Byte((uint8_t)arg);
    SD_SPI_Byte(crc);
}

/**
 * 发送命令并读取 R1 响应。
 * cmd:  命令索引（如 0、8、55…）
 * arg:  32 位参数
 * crc:  预计算的 CRC（含停止位）；普通命令因卡默认关闭 CRC 检测可传 0xFF
 * 返回 R1 字节；超时返回 0xFF
 */
static uint8_t SD_SendCmd(uint8_t cmd, uint32_t arg, uint8_t crc)
{
    uint8_t r1;
    uint16_t retry = SD_CMD_RETRY;

    SD_CS_SELECT();
    /* 命令前先给 8 个时钟，让卡完成片选切换 */
    SD_SPI_Byte(SD_DUMMY_BYTE);
    SD_SendCmdFrame(cmd, arg, crc);

    /* R1 响应：第 8 个时钟后有效，最多等若干字节 */
    while (retry--) {
        r1 = SD_SPI_Byte(SD_DUMMY_BYTE);
        if ((r1 & 0x80) == 0)
            break;
    }
    s_last_r1 = r1;                 /* 诊断：记录本次 R1 */
    return r1;
}

/* ---------------- 卡初始化辅助 ---------------- */

/** 上电：CS 拉高，发 ≥74 个时钟（MOSI 保持高） */
static void SD_PowerOn(void)
{
    SD_CS_DESELECT();
    SD_SPI_DummyClocks(10);     /* 80 个时钟 > 74 */
}

/** 发送 CMD0 使卡进入 SPI idle 状态 */
static uint8_t SD_GoIdle(void)
{
    uint8_t r1;
    uint16_t retry;

    for (retry = 0; retry < SD_MAX_RETRY; retry++) {
        r1 = SD_SendCmd(CMD0_GO_IDLE_STATE, 0, 0x95);
        if (r1 == R1_IDLE_STATE) {
            SD_CS_DESELECT();
            return 1;
        }
        SD_CS_DESELECT();
        SD_SPI_Byte(SD_DUMMY_BYTE);
    }
    return 0;
}

/** 发送 CMD8 检测 SD 2.x 规范；返回 1=支持，0=不支持/1.x/MMC */
static uint8_t SD_CheckVoltage(void)
{
    uint8_t r1, r7[4];
    uint8_t cmd8_crc = 0x87;    /* CRC7(48 00 00 01 AA) */

    r1 = SD_SendCmd(CMD8_SEND_IF_COND, 0x000001AA, cmd8_crc);
    if (r1 & R1_ILLEGAL_CMD) {          /* 不支持 CMD8 → 1.x 或 MMC */
        SD_CS_DESELECT();
        return 0;
    }
    /* 读取 R7 剩余 4 字节，检查回显电压与校验图案 */
    r7[0] = SD_SPI_Byte(SD_DUMMY_BYTE);
    r7[1] = SD_SPI_Byte(SD_DUMMY_BYTE);
    r7[2] = SD_SPI_Byte(SD_DUMMY_BYTE);
    r7[3] = SD_SPI_Byte(SD_DUMMY_BYTE);
    SD_CS_DESELECT();

    if ((r1 == R1_IDLE_STATE) && (r7[2] == 0x01) && (r7[3] == 0xAA))
        return 1;                        /* SD 2.x */
    return 0;
}

/** 循环发送 CMD55+ACMD41 直到卡退出 idle */
static uint8_t SD_WaitCardReady(uint8_t hcs)
{
    uint8_t r1;
    uint16_t retry;

    for (retry = 0; retry < SD_MAX_RETRY; retry++) {
        SD_SendCmd(CMD55_APP_CMD, 0, 0xFF);
        SD_CS_DESELECT();
        r1 = SD_SendCmd(ACMD41_SD_SEND_OP_COND, hcs ? 0x40000000 : 0, 0xFF);
        SD_CS_DESELECT();
        if (r1 == 0)
            return 1;                    /* 初始化完成 */
        if (r1 & (R1_ILLEGAL_CMD | R1_PARAMETER_ERROR))
            return 0;
    }
    return 0;
}

/** 读取 OCR（CMD58），判断 SDSC / SDHC */
static uint8_t SD_ReadOCR(uint8_t *ocr)
{
    uint8_t r1;
    int i;

    r1 = SD_SendCmd(CMD58_READ_OCR, 0, 0xFF);
    if (r1 != 0) {
        SD_CS_DESELECT();
        return 0;
    }
    for (i = 0; i < 4; i++)
        ocr[i] = SD_SPI_Byte(SD_DUMMY_BYTE);
    SD_CS_DESELECT();
    return 1;
}

/** 读取 CSD 中的扇区数（仅 SDSC 用；SDHC 从 CSD 计算） */
static uint32_t SD_GetSectorsFromCSD(void)
{
    uint8_t r1, buf[16], csd_ver;
    uint32_t c_size, c_size_mult, block_len, sectors;

    r1 = SD_SendCmd(CMD9_SEND_CSD, 0, 0xFF);
    if (r1 != 0) {
        SD_CS_DESELECT();
        return 0;
    }
    /* 等待数据 token 0xFE */
    if (!SD_SPI_ReadByteTimeout(SD_CMD_RETRY, &r1) || r1 != 0xFE) {
        SD_CS_DESELECT();
        return 0;
    }
    for (int i = 0; i < 16; i++)
        buf[i] = SD_SPI_Byte(SD_DUMMY_BYTE);
    SD_SPI_DummyClocks(2);              /* 跳过 CRC16 */
    SD_CS_DESELECT();

    csd_ver = (buf[0] >> 6) & 0x03;
    if (csd_ver == 0) {                 /* CSD v1.0 */
        c_size = ((uint32_t)(buf[6] & 0x03) << 10) |
                 ((uint32_t)buf[7] << 2) |
                 ((uint32_t)((buf[8] >> 6) & 0x03));
        c_size_mult = (uint32_t)((buf[9] >> 7) & 0x01) |
                      ((uint32_t)(buf[9] & 0x03) << 1);
        block_len = 1U << (((buf[5] & 0x07) + 2));
        sectors = (c_size + 1) * (1U << (c_size_mult + 2)) * (block_len / 512);
    } else if (csd_ver == 1) {          /* CSD v2.0 (SDHC/SDXC) */
        c_size = ((uint32_t)(buf[6] & 0x3F) << 16) |
                 ((uint32_t)buf[7] << 8) |
                 (uint32_t)buf[8];
        sectors = (c_size + 1) * 1024;  /* 单位 512B */
    } else {
        return 0;
    }
    return sectors;
}

/* ==================== 公共 API ==================== */

/**
 * 根据当前 PCLK2(SPI1 时钟) 计算初始化分频，使 SCK 落在 100~400kHz。
 * 不依赖"系统一定是 72MHz"的假设——板子无 HSE 晶振时会退回 8MHz。
 * 返回 SPI_BaudRatePrescaler_* 宏值。
 */
static uint16_t SD_InitPrescaler(void)
{
    uint32_t pclk2 = SystemCoreClock;   /* APB2 无预分时 PCLK2=SYSCLK */

    if (pclk2 >= 72000000)
        return SPI_BaudRatePrescaler_256;   /* 72MHz/256 = 281kHz */
    if (pclk2 >= 36000000)
        return SPI_BaudRatePrescaler_128;   /* 36MHz/128 = 281kHz */
    if (pclk2 >= 16000000)
        return SPI_BaudRatePrescaler_64;    /* 16MHz/64  = 250kHz */
    if (pclk2 >= 8000000)
        return SPI_BaudRatePrescaler_32;    /*  8MHz/32  = 250kHz */
    return SPI_BaudRatePrescaler_16;        /*  4MHz/16  = 250kHz */
}

uint8_t SD_Init(void)
{
    uint8_t ocr[4];
    uint8_t is_v2;
    uint16_t init_prescaler;

    s_card_type = SD_TYPE_NONE;
    s_sector_count = 0;
    s_initialized = 0;
    s_init_stage = 0;
    s_last_r1 = 0xFF;

    /* 1. GPIO 初始化 */
    RCC_APB2PeriphClockCmd(SD_GPIO_CLK | SD_SPI_CLK | RCC_APB2Periph_AFIO, ENABLE);

    GPIO_InitTypeDef gpio;
    gpio.GPIO_Pin = SD_PIN_SCK | SD_PIN_MOSI;
    gpio.GPIO_Mode = GPIO_Mode_AF_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(SD_GPIO_PORT, &gpio);

    gpio.GPIO_Pin = SD_PIN_MISO;
    gpio.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(SD_GPIO_PORT, &gpio);

    gpio.GPIO_Pin = SD_PIN_CS;
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(SD_GPIO_PORT, &gpio);
    SD_CS_DESELECT();

    /* 2. SPI 低速初始化（按实际时钟动态选分频，确保 SCK≈250kHz） */
    SystemCoreClockUpdate();
    init_prescaler = SD_InitPrescaler();
    SD_SPI_SetSpeed(init_prescaler);

    /* 3. 上电时序 + 进入 idle */
    Delay_ms(50);
    SD_PowerOn();
    if (!SD_GoIdle()) {
        s_init_stage = SD_STG_IDLE;
        return SD_ERR_INIT;
    }

    /* 4. 电压检查，区分 1.x / 2.x */
    is_v2 = SD_CheckVoltage();

    /* 5. 卡就绪循环 */
    if (!SD_WaitCardReady(is_v2)) {
        s_init_stage = SD_STG_ACMD41;
        return SD_ERR_INIT;
    }

    /* 6. 读 OCR 判断 SDSC/SDHC */
    if (SD_ReadOCR(ocr)) {
        if (is_v2 && (ocr[0] & 0x40))       /* CCS 位 */
            s_card_type = SD_TYPE_SDHC;
        else if (is_v2)
            s_card_type = SD_TYPE_SDSC_V2;
        else
            s_card_type = SD_TYPE_SDSC_V1;
    } else {
        s_card_type = is_v2 ? SD_TYPE_SDSC_V2 : SD_TYPE_SDSC_V1;
    }

    /* 6. 读 OCR 判断 SDSC/SDHC —— 失败仅降级为 SDSC，不中止 */
    /*    （上面已处理，此处保留阶段号定义） */

    /* 7. SDSC 需设置块长度 512；SDHC 固定 512 */
    if (s_card_type != SD_TYPE_SDHC) {
        if (SD_SendCmd(CMD16_SET_BLOCKLEN, SD_BLOCK_SIZE, 0xFF) != 0) {
            SD_CS_DESELECT();
            s_init_stage = SD_STG_BLOCKLEN;
            return SD_ERR_INIT;
        }
        SD_CS_DESELECT();
    }

    /* 8. 获取扇区总数 */
    s_sector_count = SD_GetSectorsFromCSD();
    if (s_sector_count == 0) {
        s_init_stage = SD_STG_CSD;
        return SD_ERR_INIT;
    }

    /* 9. 切换到高速 */
    SD_SPI_SetSpeed(SD_SPI_PRESCALER_FAST);
    SD_SPI_DummyClocks(8);
    s_initialized = 1;
    return SD_OK;
}

SD_Type SD_GetType(void)
{
    return s_card_type;
}

uint32_t SD_GetSectorCount(void)
{
    return s_sector_count;
}

uint8_t SD_IsReady(void)
{
    return s_initialized && (s_card_type != SD_TYPE_NONE);
}

uint8_t SD_GetInitStage(void)
{
    return s_init_stage;
}

uint8_t SD_GetLastR1(void)
{
    return s_last_r1;
}

uint32_t SD_GetPCLK2(void)
{
    SystemCoreClockUpdate();
    return SystemCoreClock;
}

/* ---------------- 读块 ---------------- */

static uint8_t SD_ReadSingleBlock(uint8_t *buf, uint32_t sector)
{
    uint8_t r1, token;
    uint16_t retry = SD_CMD_RETRY;

    r1 = SD_SendCmd(CMD17_READ_SINGLE, sector, 0xFF);
    if (r1 != 0) {
        SD_CS_DESELECT();
        return SD_ERR_READ;
    }

    /* 等待数据起始 token 0xFE */
    if (!SD_SPI_ReadByteTimeout(retry, &token) || token != 0xFE) {
        SD_CS_DESELECT();
        return SD_ERR_READ;
    }
    for (int i = 0; i < SD_BLOCK_SIZE; i++)
        *buf++ = SD_SPI_Byte(SD_DUMMY_BYTE);
    SD_SPI_DummyClocks(2);              /* CRC16 */
    SD_CS_DESELECT();
    return SD_OK;
}

uint8_t SD_ReadBlock(uint8_t *buf, uint32_t sector, uint8_t count)
{
    uint8_t r1, token;

    if (!s_initialized || !buf || count == 0)
        return SD_ERR_NOCARD;

    /* 单块用 CMD17 */
    if (count == 1)
        return SD_ReadSingleBlock(buf, sector);

    /* 多块用 CMD18，读完发 CMD12 停止 */
    if ((uint64_t)sector + count > s_sector_count)
        return SD_ERR_ADDR;

    r1 = SD_SendCmd(CMD18_READ_MULTIPLE, sector, 0xFF);
    if (r1 != 0) {
        SD_CS_DESELECT();
        return SD_ERR_READ;
    }

    while (count--) {
        if (!SD_SPI_ReadByteTimeout(SD_CMD_RETRY, &token) || token != 0xFE) {
            SD_SendCmd(CMD12_STOP_TRANSMISSION, 0, 0xFF);
            SD_CS_DESELECT();
            return SD_ERR_READ;
        }
        for (int i = 0; i < SD_BLOCK_SIZE; i++)
            *buf++ = SD_SPI_Byte(SD_DUMMY_BYTE);
        SD_SPI_DummyClocks(2);
    }

    SD_SendCmd(CMD12_STOP_TRANSMISSION, 0, 0xFF);
    SD_CS_DESELECT();
    return SD_OK;
}

/* ---------------- 写块 ---------------- */

static uint8_t SD_WaitWriteResponse(void)
{
    uint8_t resp;
    uint16_t retry = SD_WRITE_RETRY;

    while (retry--) {
        resp = SD_SPI_Byte(SD_DUMMY_BYTE);
        if ((resp & 0x1F) == 0x05)        /* 数据被接受 */
            return SD_OK;
        if (resp & 0x0C)                  /* CRC / 写错误 */
            return SD_ERR_WRITE;
    }
    return SD_ERR_WRITE;
}

static uint8_t SD_WaitBusy(void)
{
    /* 必须在 CS 保持低电平期间等待，否则卡不会输出 busy 信号 */
    return SD_SPI_WaitReady(SD_WRITE_BUSY_TIMEOUT) ? SD_OK : SD_ERR_WRITE;
}

static uint8_t SD_WriteSingleBlock(const uint8_t *buf, uint32_t sector)
{
    uint8_t r1, resp;

    r1 = SD_SendCmd(CMD24_WRITE_SINGLE, sector, 0xFF);
    if (r1 != 0) {
        SD_CS_DESELECT();
        return SD_ERR_WRITE;
    }

    SD_SPI_Byte(0xFE);                  /* 数据 token */
    for (int i = 0; i < SD_BLOCK_SIZE; i++)
        SD_SPI_Byte(*buf++);
    SD_SPI_DummyClocks(2);              /* 哑 CRC16 */

    resp = SD_WaitWriteResponse();
    if (resp != SD_OK) {
        SD_CS_DESELECT();
        return resp;
    }
    /* CS 保持拉低，等卡完成内部写编程后再释放 */
    resp = SD_WaitBusy();
    SD_CS_DESELECT();
    return resp;
}

uint8_t SD_WriteBlock(const uint8_t *buf, uint32_t sector, uint8_t count)
{
    uint8_t r1, resp;

    if (!s_initialized || !buf || count == 0)
        return SD_ERR_NOCARD;
    if ((uint64_t)sector + count > s_sector_count)
        return SD_ERR_ADDR;

    if (count == 1)
        return SD_WriteSingleBlock(buf, sector);

    /* 多块写 CMD25，结束发停止 token 0xFD */
    r1 = SD_SendCmd(CMD25_WRITE_MULTIPLE, sector, 0xFF);
    if (r1 != 0) {
        SD_CS_DESELECT();
        return SD_ERR_WRITE;
    }

    while (count--) {
        SD_SPI_Byte(0xFE);
        for (int i = 0; i < SD_BLOCK_SIZE; i++)
            SD_SPI_Byte(*buf++);
        SD_SPI_DummyClocks(2);

        resp = SD_WaitWriteResponse();
        if (resp != SD_OK) {
            SD_SPI_Byte(0xFD);
            SD_CS_DESELECT();
            return resp;
        }
        resp = SD_WaitBusy();           /* CS 保持低，等本块编程完成 */
        if (resp != SD_OK) {
            SD_SPI_Byte(0xFD);
            SD_CS_DESELECT();
            return resp;
        }
    }

    SD_SPI_Byte(0xFD);                  /* STOP_TRAN token */
    SD_SPI_DummyClocks(8);
    resp = SD_WaitBusy();               /* 释放前等最后一块写完 */
    SD_CS_DESELECT();
    return resp;
}
