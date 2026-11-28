#ifndef APP_KEY_OPER_H
#define APP_KEY_OPER_H
#include "Int_key.h"
#include "Com_type.h"
#include "semphr.h"
void APP_key_oper_Init(Key_status_value *key_status_value);
void APP_key_oper_scan(Key_status_value *key_status_value,Intercom *Intercom_data);

#endif // APP_KEY_OPER_H

