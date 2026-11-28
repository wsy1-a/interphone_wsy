#ifndef INT_W25QXX_H
#define INT_W25QXX_H
#include "gpio.h"
#include "spi.h"
#include <stdio.h>
#include "i2s.h"
#include "Int_MAX98357.h"
void Int_W25Q_Init(void);
void Int_W25Q_DeInit(void);   /* 把 PA15 还给 I2S3_WS（MAX98357 的 LRCLK） */

/* W25Q 片选：PA15，低电平选中 */
#define W25Q_CS_LOW   HAL_GPIO_WritePin(GPIOA, GPIO_PIN_15, GPIO_PIN_RESET)
#define W25Q_CS_HIGH HAL_GPIO_WritePin(GPIOA, GPIO_PIN_15, GPIO_PIN_SET)


void Int_W25Q_WriteData(uint32_t addr,uint8_t *data,uint16_t len);
void Int_W25Q_ReadData(uint32_t addr,uint8_t *data,uint16_t len);
void Int_W25Q_EraseSector(uint32_t addr,uint8_t earse_type);

#endif // INT_W25QXX_H
