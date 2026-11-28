#include "APP_nRF.h"


uint16_t CRC16_Calc(uint8_t *buf, uint16_t len);
/**
 * @brief 初始化频道信息：设备id 功能标记 频道号
 *
 * @param Intercom_data
 */
void APP_nRF_Init(Intercom *Intercom_data)
{
    Intercom_data->channel_num = 0x01;
    Intercom_data->fun_num = 0x01;
    Intercom_data->device_id = Device_ID;
}

/**
 * @brief 数据包定义
 * 大小：32 字节(nrf 模块最多 32 字节)
 * 设备id:1
 * 频道号:1
 * 功能标记:1
 * 负载:26 字节 = 13 个 int16 采样
 * 填充:1 字节
 * crc:2 字节  低位在前  高位在后
 */
uint8_t APP_nRF_DataPack(Intercom *intercom_data, uint8_t *out)
{
    /* FIFO 里不够一包就不发 */
    if (Int_Inmp441_Buffered() < SAMPLES_PER_PACKET)
    {
        return 0;
    }

    out[0] = intercom_data->device_id;
    out[1] = intercom_data->channel_num;
    out[2] = intercom_data->fun_num;

    for (uint8_t i = 0; i < SAMPLES_PER_PACKET; i++)
    {
        int32_t s32 = Int_Inmp441_ReadData();
        int16_t s16 = (int16_t)(s32 >> 8);        /* 24 位取高 16 位 */
        out[3 + i * 2]     = (uint8_t)(s16 & 0xFF);
        out[3 + i * 2 + 1] = (uint8_t)((s16 >> 8) & 0xFF);
    }
    out[29] = 0;                                  /* 填充位 */

    uint16_t crc = CRC16_Calc(out, 30);
    out[30] = crc & 0xFF;                          /* 低位在前 */
    out[31] = (crc >> 8) & 0xFF;                   /* 高位在后 */
    return 1;
}

/**
 * @brief 解析数据包
 * 大小：<=32字节(nrf模块最多32字节)
 * 设备id:1
 * 频道号:1
 * 功能标记:1
 * 负载:25b  24b有效数位 多出来的一位填充0
 * crc:2byte 低位在前  高位在后
 * @param data
 */
;

uint8_t APP_nRF_aysData(uint8_t *data, Intercom *intercom_data, int32_t *Load_data)
{
    // 拆分收到的数据包
    uint16_t crc = CRC16_Calc(&data[0], 30);
    // 原始 crc
    uint16_t original_crcCode = data[30] | (data[31] << 8); // 低位在前  高位在后
    if (original_crcCode != crc)
    {
        return 0;
    }

    // 校验设备 id，频道号，功能标记
    if (data[0] != intercom_data->device_id ||
        data[1] != intercom_data->channel_num ||
        data[2] != intercom_data->fun_num)
    {
        return 0;
    }

    /* 解析负载数据：13 个 int16，小端序 */
    for (uint8_t i = 0; i < SAMPLES_PER_PACKET; i++)
    {
        int16_t s16 = (int16_t)(data[3 + i * 2] | (data[3 + i * 2 + 1] << 8));
        Load_data[i] = (int32_t)s16 << 8;   /* 左移 8 位对齐回 24 位，振幅和发送端一致 */
    }
    return 1;
}

// CRC16  校验函数
uint16_t CRC16_Calc(uint8_t *buf, uint16_t len)
{
    uint16_t crc = 0xFFFF;
    for (uint16_t i = 0; i < len; i++)
    {
        crc ^= buf[i];
        for (uint8_t j = 0; j < 8; j++)
        {
            if (crc & 0x0001)
                crc = (crc >> 1) ^ 0xA001;
            else
                crc >>= 1;
        }
    }

    return crc;
}
