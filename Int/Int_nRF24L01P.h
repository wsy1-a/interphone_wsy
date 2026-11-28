#ifndef INT_NRF24L01P_H
#define INT_NRF24L01P_H

#include "spi.h"
#include "gpio.h"
#include "usart.h"
#include <string.h>
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
//SI24R1 PIN DEFINITION
#define	MOSI      P13             // Master Out, Slave In pin (output)
#define	MISO      P10             // Master In, Slave Out pin (input)
#define	SCK       P12             // Serial Clock pin, (output)
#define	CSN       P15             // Slave Select pin, (output to CSN)
#define	CE        P14             // Chip Enable pin signal (output)
#define	IRQ       P11             // Interrupt signal, from nRF24L01 (input)

#define TX_ADR_WIDTH   5  				// 5�ֽڿ��ȵķ���/���յ�ַ
#define TX_PLOAD_WIDTH 32  				// ����ͨ����Ч���ݿ���

//********************************************************************************************************************//
// SPI(SI24R1) commands
#define SI24R1_READ_REG        0x00  // Define read command to register
#define SI24R1_WRITE_REG       0x20  // Define write command to register
#define RD_RX_PLOAD     0x61  // Define RX payload register address
#define WR_TX_PLOAD     0xA0  // Define TX payload register address
#define FLUSH_TX        0xE1  // Define flush TX register command
#define FLUSH_RX        0xE2  // Define flush RX register command
#define REUSE_TX_PL     0xE3  // Define reuse TX payload register command
#define NOP             0xFF  // Define No Operation, might be used to read status register

//********************************************************************************************************************//
// SPI(SI24R1) registers(addresses)
#define CONFIG          0x00  // 'Config' register address
#define EN_AA           0x01  // 'Enable Auto Acknowledgment' register address
#define EN_RXADDR       0x02  // 'Enabled RX addresses' register address
#define SETUP_AW        0x03  // 'Setup address width' register address
#define SETUP_RETR      0x04  // 'Setup Auto. Retrans' register address
#define RF_CH           0x05  // 'RF channel' register address
#define RF_SETUP        0x06  // 'RF setup' register address
#define STATUS          0x07  // 'Status' register address
#define OBSERVE_TX      0x08  // 'Observe TX' register address
#define RSSI            0x09  // 'Received Signal Strength Indecator' register address
#define RX_ADDR_P0      0x0A  // 'RX address pipe0' register address
#define RX_ADDR_P1      0x0B  // 'RX address pipe1' register address
#define RX_ADDR_P2      0x0C  // 'RX address pipe2' register address
#define RX_ADDR_P3      0x0D  // 'RX address pipe3' register address
#define RX_ADDR_P4      0x0E  // 'RX address pipe4' register address
#define RX_ADDR_P5      0x0F  // 'RX address pipe5' register address
#define TX_ADDR         0x10  // 'TX address' register address
#define RX_PW_P0        0x11  // 'RX payload width, pipe0' register address
#define RX_PW_P1        0x12  // 'RX payload width, pipe1' register address
#define RX_PW_P2        0x13  // 'RX payload width, pipe2' register address
#define RX_PW_P3        0x14  // 'RX payload width, pipe3' register address
#define RX_PW_P4        0x15  // 'RX payload width, pipe4' register address
#define RX_PW_P5        0x16  // 'RX payload width, pipe5' register address
#define FIFO_STATUS     0x17  // 'FIFO Status Register' register address

//********************************************************************************************************************//
// STATUS Register 
#define RX_DR						0x40  /**/
#define TX_DS						0x20
#define MAX_RT					0x10

#define CSN_LOW HAL_GPIO_WritePin(NRF24L01_CSN_GPIO_Port,NRF24L01_CSN_Pin,GPIO_PIN_RESET)
#define CSN_HIGH HAL_GPIO_WritePin(NRF24L01_CSN_GPIO_Port,NRF24L01_CSN_Pin,GPIO_PIN_SET)

#define CE_LOW HAL_GPIO_WritePin(NRF24L01_CE_GPIO_Port,NRF24L01_CE_Pin,GPIO_PIN_RESET)
#define CE_HIGH HAL_GPIO_WritePin(NRF24L01_CE_GPIO_Port,NRF24L01_CE_Pin,GPIO_PIN_SET)
//********************************************************************************************************************//
//                                        FUNCTION's PROTOTYPES                                                       //
//********************************************************************************************************************//
//SI24R1 API Functions
void Int_SI24R1_Init_T(void); //SI24R1 Pin Init
void Int_SI24R1_Init_R(void); //SI24R1 Pin Init
uint8_t Int_SI24R1_Write_Byte(uint8_t cmd, uint8_t value); 
uint8_t Int_SI24R1_Write_Bytes(uint8_t cmd, const uint8_t *pBuf, uint8_t bytes);

uint8_t Int_SI24R1_Read_Byte(uint8_t cmd);
uint8_t Int_SI24R1_Read_Bytes(uint8_t cmd, uint8_t *pBuf, uint8_t bytes);

void Int_SI24R1_RX_Mode(void);
void Int_SI24R1_TX_Mode(void);
uint8_t Int_SI24R1_RxPacket(uint8_t *rxbuf);
uint8_t Int_SI24R1_TxPacket(uint8_t *txbuf);

//********************************************************************************************************************//
#endif // INT_NRF24L01P_H

