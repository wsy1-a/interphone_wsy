#ifndef INT_KEY_H
#define INT_KEY_H
#include "Com_type.h"
#include "gpio.h"
#include "FreeRTOS.h"
#include "task.h"

#define READPPT() HAL_GPIO_ReadPin(PPT_GPIO_Port,PPT_Pin)
#define READADD() HAL_GPIO_ReadPin(ADD_GPIO_Port,ADD_Pin)
#define READSUB() HAL_GPIO_ReadPin(SUB_GPIO_Port,SUB_Pin)
#define READFC() HAL_GPIO_ReadPin(FC_GPIO_Port,FC_Pin)

Key_type Int_key_scan(void);


#endif // INT_KEY_H
