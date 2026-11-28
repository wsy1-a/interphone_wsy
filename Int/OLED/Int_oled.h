#ifndef INT_OLED_H
#define INT_OLED_H
#include "i2c.h"
// 从机地址
#define OLED_I2C_ADDR  (0x3C << 1) 
// #include "Com_oledfont.h"


#define OLED_CMD  0	//写命令
#define OLED_DATA 1	//写数据





void OLED_ClearPoint(uint8_t x,uint8_t y);
void OLED_ColorTurn(uint8_t i);   //反显函数
void OLED_DisplayTurn(uint8_t i);  //翻转显示
void OLED_WR_Byte(uint8_t dat,uint8_t cmd);  //写数据或者写命令
void OLED_DisPlay_On(void); //开始oled显示
void OLED_DisPlay_Off(void); //关闭oled显示
void OLED_Refresh(void);   //刷写
void OLED_Clear(void); //清屏
void OLED_DrawPoint(uint8_t x,uint8_t y);
void OLED_ShowChar(uint8_t x,uint8_t y,uint8_t chr,uint8_t size1);  //显示一个字符
void OLED_ShowString(uint8_t x,uint8_t y,uint8_t *chr,uint8_t size1); //显示一个字符串
void OLED_ShowNum(uint8_t x,uint8_t y,uint32_t num,uint8_t len,uint8_t size1); //显示2个数字
void OLED_ShowChinese(uint8_t x,uint8_t y,uint8_t num,uint8_t size1);    //显示中文
void OLED_ScrollDisplay(uint8_t num,uint8_t space);
void OLED_WR_BP(uint8_t x,uint8_t y);       //配置显示的起始位置
void OLED_ShowPicture(uint8_t x0,uint8_t y0,uint8_t x1,uint8_t y1,uint8_t BMP[]);
void OLED_Init(void);

#endif // INT_OLED_H
