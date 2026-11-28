#ifndef INT_INMP441_H
#define INT_INMP441_H
#include "i2s.h"
#include <stdio.h>
#include <string.h>
#include "FreeRTOS.h"
#include "task.h"
void Int_Inmp441_Init(void);


int Int_Inmp441_ReadData(void);
uint16_t Int_Inmp441_Buffered(void);
void Int_Inmp441_Clear_Fifo(void);

#endif // !INT_INMP441_H
