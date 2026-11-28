#ifndef APP_TASK_H
#define APP_TASK_H
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include "Int_nRF24L01P.h"
#include "APP_talkback_main.h"
#include "Com_type.h"
#include "APP_key_oper.h"
#include "Int_INMP441.h"
#include "Int_oled.h"
#include "iwdg.h"
void App_Task_Init(void);

#endif // !APP_TASK_H
