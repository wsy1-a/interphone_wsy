#ifndef APP_NRF_H
#define APP_NRF_H
#include "gpio.h"
#include "Com_type.h"
#include "Int_INMP441.h"
#include <stdio.h>
#include <string.h>
/* 每包采样数：(32 - 3头 - 2CRC) / 2字节 = 13，剩 1 字节填充 */
#define SAMPLES_PER_PACKET  13
uint8_t APP_nRF_DataPack(Intercom *Intercom_data, uint8_t *out);
void APP_nRF_Init(Intercom *Intercom_data);
uint8_t APP_nRF_aysData(uint8_t *data,Intercom *intercom_data,int32_t *Load_data);
#endif // !APP_NRF_H
