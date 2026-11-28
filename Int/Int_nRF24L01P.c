#include "Int_nRF24L01P.h"

// ??? ??????????????????
uint8_t TX_ADDRESS[TX_ADR_WIDTH] = {0x0A, 0x01, 0x07, 0x0E, 0x01}; // ????????????????

static uint8_t SPI_RW(uint8_t byte)
{
	uint8_t buff = 0;
	HAL_SPI_TransmitReceive(&hspi1, &byte, &buff, 1, 1000);
	return buff; 
	
}

/**
 * @brief ��??????
 *
 * @param cmd  ????
 * @param value  ?��???????
 * @return uint8_t
 */
uint8_t Int_SI24R1_Write_Byte(uint8_t cmd, uint8_t value)
{
	uint8_t status;

	CSN_LOW;
	// ??��??????
	status = SPI_RW(cmd);

	// ??��??????
	SPI_RW(value);
	CSN_HIGH;

	return (status);
}

/**
 * @brief ��??????
 *
 * @param cmd
 * @param pBuf
 * @param bytes
 * @return uint8_t
 */
uint8_t Int_SI24R1_Write_Bytes(uint8_t cmd, const uint8_t *pBuf, uint8_t bytes)
{
	uint8_t status, byte_ctr;

	CSN_LOW;
	status = SPI_RW(cmd);
	for (byte_ctr = 0; byte_ctr < bytes; byte_ctr++)
	{
		SPI_RW(*pBuf++);
	}

	CSN_HIGH;
	return (status);
}

/**
 * @brief  �������ֽ�
 *
 * @param cmd
 * @return uint8_t
 */
uint8_t Int_SI24R1_Read_Byte(uint8_t cmd)
{
	uint8_t value;

	CSN_LOW;
	SPI_RW(cmd);
	value = SPI_RW(0);
	CSN_HIGH;

	return (value);
}

/**
 * @brief ������ֽ�
 *
 * @param cmd
 * @param pBuf
 * @param bytes
 * @return uint8_t
 */
uint8_t Int_SI24R1_Read_Bytes(uint8_t cmd, uint8_t *pBuf, uint8_t bytes)
{
	uint8_t status, byte_ctr;

	CSN_LOW;
	status = SPI_RW(cmd);
	for (byte_ctr = 0; byte_ctr < bytes; byte_ctr++)
		pBuf[byte_ctr] = SPI_RW(0);
	CSN_HIGH;

	return (status);
}

/**
 * @brief �������ģʽ
 *
 */
void Int_SI24R1_RX_Mode(void)
{
	CE_LOW;
	Int_SI24R1_Write_Bytes(SI24R1_WRITE_REG + RX_ADDR_P0, TX_ADDRESS, TX_ADR_WIDTH); // ?????��???????0??��?????��??????????
	Int_SI24R1_Write_Byte(SI24R1_WRITE_REG + EN_AA, 0x01);							  // ?????????0??????
	Int_SI24R1_Write_Byte(SI24R1_WRITE_REG + EN_RXADDR, 0x01);						  // ?????????0
	Int_SI24R1_Write_Byte(SI24R1_WRITE_REG + RF_CH, 40);							  // ?????????0x40
	Int_SI24R1_Write_Byte(SI24R1_WRITE_REG + RX_PW_P0, TX_PLOAD_WIDTH);			  // ???????0???????????????��????????
	Int_SI24R1_Write_Byte(SI24R1_WRITE_REG + RF_SETUP, 0x0f);						  // ?????????2Mbps?????��??7dBm
	Int_SI24R1_Write_Byte(SI24R1_WRITE_REG + CONFIG, 0x0f);						  // CRC????16��CRC��?�??��??????
	CE_HIGH;
}

/**
 * @brief ���뷢��ģʽ
 *
 */
void Int_SI24R1_TX_Mode(void)
{
	CE_LOW;
	Int_SI24R1_Write_Bytes(SI24R1_WRITE_REG + TX_ADDR, TX_ADDRESS, TX_ADR_WIDTH);	  // ��??????
	Int_SI24R1_Write_Bytes(SI24R1_WRITE_REG + RX_ADDR_P0, TX_ADDRESS, TX_ADR_WIDTH); // ??????????��??????????0?????????????

	Int_SI24R1_Write_Byte(SI24R1_WRITE_REG + EN_AA, 0x01);		 // ?????????0??????
	Int_SI24R1_Write_Byte(SI24R1_WRITE_REG + EN_RXADDR, 0x01);	 // ?????????0
	Int_SI24R1_Write_Byte(SI24R1_WRITE_REG + SETUP_RETR, 0x1a); // ????????????250us+86us????????10??
	Int_SI24R1_Write_Byte(SI24R1_WRITE_REG + RF_CH, 40);		 // ???
	Int_SI24R1_Write_Byte(SI24R1_WRITE_REG + RF_SETUP, 0x0f);	 // ?????????2Mbps?????��??7dBm
	Int_SI24R1_Write_Byte(SI24R1_WRITE_REG + CONFIG, 0x0e);	 // CRC????16��CRC��?�???
	// Int_SI24R1_Write_Byte(SI24R1_WRITE_REG + SETUP_AW, 0x03); // 0x03=5�ֽڵ�ַ����	
	CE_HIGH;
}

/**
 * @brief ��������
 *
 * @param rxbuf
 * @return uint8_t   1ʧ�� 0�ɹ�
 */
uint8_t Int_SI24R1_RxPacket(uint8_t *rxbuf)
{
	uint8_t state;
	state = Int_SI24R1_Read_Byte(STATUS);			  // ?????????????
	Int_SI24R1_Write_Byte(SI24R1_WRITE_REG + STATUS, state); // ???RX_DS?��???��

	if ((Int_SI24R1_Read_Byte(FIFO_STATUS) & 0x01) == 0) // ?????????
	{
		Int_SI24R1_Read_Bytes(RD_RX_PLOAD, rxbuf, TX_PLOAD_WIDTH); // ???????
		return 0;
	}
	return 1;   
}

/**
 * @brief ��������
 *
 * @param txbuf Ҫ����������
 * @return uint8_t  
 */
uint8_t Int_SI24R1_TxPacket(uint8_t *txbuf)
{
	uint8_t state;
	CE_LOW;
	Int_SI24R1_Write_Bytes(WR_TX_PLOAD, txbuf, TX_PLOAD_WIDTH);
	CE_HIGH;

	// ?????????? ????? ??????????
	state = Int_SI24R1_Read_Byte(STATUS);
	while (!(state & (MAX_RT | TX_DS))) // ???????????????????
	{
		state = Int_SI24R1_Read_Byte(STATUS); // ?????
	}

	Int_SI24R1_Write_Byte(SI24R1_WRITE_REG + STATUS, state); // ????��?
	if (state & MAX_RT)
	{
		Int_SI24R1_Write_Byte(FLUSH_TX, 0xff); // ??????????????????��
		return 1;
	}
	if (state & TX_DS)
	{
		return 0;
	}
	return 1; // ����ʧ��
}

/**
 * @brief �Լ�
 *
 */

static uint8_t Int_SI24R1_Self_Check(void)
{
	// ??????��??????
	// Cmd = SI24R1_WRITE_REG + TX_ADDR
	// ????=TX_ADDRESS
	Int_SI24R1_Write_Bytes(SI24R1_WRITE_REG + TX_ADDR, TX_ADDRESS, TX_ADR_WIDTH);
	// ?????????????
	uint8_t rx_buff[TX_ADR_WIDTH] = {0};
	Int_SI24R1_Read_Bytes(SI24R1_READ_REG + TX_ADDR, rx_buff, TX_ADR_WIDTH);
	if (memcmp(rx_buff, TX_ADDRESS, TX_ADR_WIDTH) == 0)
	{
		return 0;
	}
	return 1;
}

void Int_SI24R1_Init_T(void)
{
	vTaskDelay(120);
	
	// ״̬��
	Int_SI24R1_Write_Byte(SI24R1_WRITE_REG + CONFIG, 0x00);

	//״̬��
	Int_SI24R1_Write_Byte(SI24R1_WRITE_REG + CONFIG, 0x02);
	vTaskDelay(3);
	{
		uint8_t retry;
		for (retry = 0; Int_SI24R1_Self_Check() != 0 && retry < 10; retry++)
		{
			vTaskDelay(50);
		}
	}
	//���뷢��ģʽ
	Int_SI24R1_TX_Mode();
	// printf("into TX Mode\n");
}


void Int_SI24R1_Init_R(void)
{
	vTaskDelay(120);

	// ״̬��
	Int_SI24R1_Write_Byte(SI24R1_WRITE_REG + CONFIG, 0x00);

	//״̬��
	Int_SI24R1_Write_Byte(SI24R1_WRITE_REG + CONFIG, 0x02);
	vTaskDelay(3);
		{
		uint8_t retry;
		for (retry = 0; Int_SI24R1_Self_Check() != 0 && retry < 10; retry++)
		{
			vTaskDelay(50);
		}
	}
	//���뷢��ģʽ
	Int_SI24R1_RX_Mode();
	// printf("into RX Mode\n");
}
