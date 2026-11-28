#include "Int_w25Qxx.h"

extern SPI_HandleTypeDef hspi1;

/*
 * W25Q 与 SI24R1 共用 SPI1 外设，但引脚不同：
 *   SI24R1：PA5=SCK  PA6=MISO  PA7=MOSI（MX_SPI1_Init + MspInit 已配置）
 *   W25Q  ：PB3=SCK  PB4=MISO  PB5=MOSI，PA15=CS
 *
 * F4 上没有 AFIO 重映射这种东西：把引脚的 Alternate 配成 AF5，
 * SPI1 信号就会同时出现在 PA 和 PB 两组脚上（F4 允许多个引脚挂同一 AF）。
 *
 * SPI1 外设参数（2LINES 全双工、Mode0、8bit、软件 NSS）沿用 MX_SPI1_Init
 * 的配置即可，W25Q 完全兼容，所以这里不再 HAL_SPI_Init / HAL_SPI_DeInit，

 */
static void Int_W25Q_WriteEnable(void);
static void W25Q_WaitBusy(void);
static uint8_t W25Q_ReadSR(void);
void Int_W25Q_Init(void)
{
    HAL_GPIO_WritePin(MAX_98357_SD_GPIO_Port,MAX_98357_SD_Pin,GPIO_PIN_RESET);
    /* 注意：这里不能再 HAL_I2S_DeInit(&hi2s3)。
       flash 与功放共用 PA15，但 I2S3 外设必须一直保持运行，
       否则功放的发送中断泵(HAL_I2S_TxCpltCallback)会被停掉，采样永远发不出去。
       读/写 flash 期间只需把 PA15 临时改成 CS，WS 信号自然断开、功放静音即可。 */
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    /* W25Q 片选 PA15：推挽输出，默认拉高（不选中）。
       配成普通 GPIO 后自动脱离 AF0(JTDI)，无需额外"释放 JTAG"操作 */
    GPIO_InitStruct.Pin = GPIO_PIN_15;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_15, GPIO_PIN_SET);

    /* SPI1 第二组引脚：PB3=SCK  PB4=MISO  PB5=MOSI，统一 AF_PP + AF5 */
    GPIO_InitStruct.Pin = GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF5_SPI1;

    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    /* 录音期间把 nRF 那组 SPI1 引脚 PA5/6/7 摘掉（设成模拟），
       避免 PA6(nRF MISO) 与 PB4(W25Q DO) 在 MISO 线上线，读回 0xFF/0x7F 垃圾 */
    GPIO_InitStruct.Pin = GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

}

/*
 * 退出录音：PA15 还给 I2S3，同时把 PB3/PB4/PB5 从 SPI1 上彻底断开。
 *
 * 1) PA15 → AF6（I2S3_WS / MAX98357 的 LRCLK）。I2S3 外设本身没停过
 *    （TxCpltCallback 一直在续发），切回复用后 WS 时钟立刻恢复。
 *
 * 2) PB3/PB4/PB5 必须恢复成模拟输入（断开 AF5）。原因：
 *    PA15 物理上连着 W25Q 的 CS，还给 I2S3 后它变成持续翻转的 LRCLK，
 *    会以音频速率不停"选中"W25Q；如果 PB3/PB5 仍挂在 SPI1 上，
 *    与 SI24R1 通信的 SCK/MOSI 会镜像到这两根脚，W25Q 会把这些流量
 *    当成对自己的随机命令，其 DO（PB4）随即主动驱动电平——而 PB4
 *    和 SI24R1 的 MISO（PA6）共用 SPI1 的输入，线与之后会把 SI24R1
 *    的 SPI 读写随机污染成 0，表现为间歇性丢包、对讲声音卡顿。
 *    全部断开后，W25Q 只能看到 CS 电平变化、没有任何时钟，保持高阻，安全。
 */
void Int_W25Q_DeInit(void)
{
    HAL_GPIO_WritePin(MAX_98357_SD_GPIO_Port,MAX_98357_SD_Pin,GPIO_PIN_SET);
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    /* PA15 → I2S3_WS（AF6） */
    GPIO_InitStruct.Pin = GPIO_PIN_15;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = GPIO_AF6_SPI3;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* PB3/PB4/PB5 → 模拟输入：从 SPI1 的 AF 输入网络中完全断开 */
    GPIO_InitStruct.Pin = GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    /* PA5/6/7 → 恢复为 SPI1（nRF 的 SCK/MISO/MOSI），退出录音后 nRF 才能继续通信 */
    GPIO_InitStruct.Pin = GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF5_SPI1;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* 不再 MX_I2S3_Init()：I2S3 从未被 DeInit，PC10/PC12 也从未被动过，
       只需把 PA15 还回 AF6，WS 时钟立刻恢复，功放泵继续自续。 */
}

// 状态寄存器读取
static uint8_t W25Q_ReadSR(void)
{
    uint8_t tx[2] = {0x05, 0xFF}; /* 命令 + 显式 dummy */
    uint8_t rx[2] = {0, 0};
    W25Q_CS_LOW;
    HAL_SPI_TransmitReceive(&hspi1, tx, rx, 2, 100);
    W25Q_CS_HIGH;
    return rx[1];
}

// 等待
static void W25Q_WaitBusy(void)
{
    uint32_t t0 = HAL_GetTick();
    while (W25Q_ReadSR() & 0x01)
    { // BUSY 位为 1 时持续等待

        // if (HAL_GetTick() - t0 > 1000)
        // {
        //     printf("W25Q_ReadSR:%d\n", W25Q_ReadSR());
        //     /* 卡死了，看看芯片还活着吗 */
        //     uint8_t cmd = 0x9F, id[3] = {0, 0, 0};
        //     W25Q_CS_LOW;
        //     HAL_SPI_Transmit(&hspi1, &cmd, 1, 100);
        //     HAL_SPI_Receive(&hspi1, id, 3, 100);
        //     W25Q_CS_HIGH;
        //     printf("timeout! ID=%02X %02X %02X\r\n", id[0], id[1], id[2]);
        //     return;
        // }
    }
    return;
}

/**
 * @brief 开启写使能
 *
 */
static void Int_W25Q_WriteEnable(void)
{
    uint8_t cmd = 0x06;
    W25Q_CS_LOW;
    HAL_SPI_Transmit(&hspi1, &cmd, 1, 100);
    W25Q_CS_HIGH;
}

/**
 * @brief 擦除   每个块中是包含了 16 个扇区吗  块：64kb
 * 扇区擦除————————>0x20   块擦除 32K——————>0x52
 * @param addr   要擦除的地址  地址为24位的
 */
void Int_W25Q_EraseSector(uint32_t addr, uint8_t earse_type)
{
    uint8_t rx[30] = {0};
    uint8_t cmd[4] = {0};
    // 1.开启写使能
    Int_W25Q_WriteEnable();
    cmd[0] = earse_type;
    cmd[1] = (addr >> 16) & 0xFF;
    cmd[2] = (addr >> 8) & 0xFF;
    cmd[3] = addr & 0xFF;
    W25Q_CS_LOW;
    HAL_SPI_TransmitReceive(&hspi1, cmd, rx, 4, 1000);
    W25Q_CS_HIGH;

    W25Q_WaitBusy(); // 等待处理完成
}

/**
 * @brief 写入数据  页写入256byte
 *
 * @param addr   要写入的地址
 */
void Int_W25Q_WriteData(uint32_t addr, uint8_t *data, uint16_t len)
{
    uint8_t cmd[4] = {0};
    // 开启写使能
    Int_W25Q_WriteEnable();

    // 准备写入的数据
    cmd[0] = 0x02;
    cmd[1] = (addr >> 16) & 0xFF;
    cmd[2] = (addr >> 8) & 0xFF;
    cmd[3] = addr & 0xFF;

    W25Q_CS_LOW;
    // 告诉w25q 要开始写数据了
    HAL_SPI_Transmit(&hspi1, cmd, 4, 1000);
    HAL_SPI_Transmit(&hspi1, data, len, 1000);
    W25Q_CS_HIGH;
    // 等待写完成
    W25Q_WaitBusy();
}

/**
 * @brief 读数据
 *
 * @param addr
 * @param data
 * @param len
 */
void Int_W25Q_ReadData(uint32_t addr, uint8_t *data, uint16_t len)
{
    uint8_t cmd[4] = {0};
    cmd[0] = 0x03;
    cmd[1] = (addr >> 16) & 0xFF;
    cmd[2] = (addr >> 8) & 0xFF;
    cmd[3] = addr & 0xFF;
    W25Q_CS_LOW;
    // 告诉w25q 要开始读数据了
    HAL_SPI_Transmit(&hspi1, cmd, 4, 1000);
    HAL_SPI_Receive(&hspi1, data, len, 1000);
    W25Q_CS_HIGH;
    // 等待读完成
    // W25Q_WaitBusy();
}
