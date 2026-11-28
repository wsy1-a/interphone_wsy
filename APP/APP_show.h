#ifndef APP_SHOW_H
#define APP_SHOW_H
#include "Int_oled.h"
#include "Com_type.h"
#include "stdio.h"
#include <string.h>
#include "FreeRTOS.h"
#include "semphr.h"
void APP_show_init(void);

void APP_show_Real_time(Intercom *Intercom_data,Key_status_value key_status_value);
#endif // APP_SHOW_H

