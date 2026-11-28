#include "APP_key_oper.h"
extern SemaphoreHandle_t xMutex;
extern uint8_t tb_state;
//初始化按键信息

void APP_key_oper_Init(Key_status_value *key_status_value){
    key_status_value->channel_num = 1;
    key_status_value->ppt_status = 0;
    key_status_value->audio_record = 0;
}

void APP_key_oper_scan(Key_status_value *key_status_value, Intercom *Intercom_data)
{
    Key_type key_type = Int_key_scan();
    switch (key_type)
    {
    case KEY_PPT:
        key_status_value->ppt_status = 1;
        break;
    case KEY_ADD:
        // 获取锁，等待时间portMAX_DELAY永久等待
        if (xSemaphoreTake(xMutex, portMAX_DELAY) == pdTRUE)
        {
            Intercom_data->channel_num++;
            xSemaphoreGive(xMutex); // 用完释放锁
        }
        break;
    case KEY_SUB:
        if (xSemaphoreTake(xMutex, portMAX_DELAY) == pdTRUE)
        {
            if (Intercom_data->channel_num > 1)
            {
                Intercom_data->channel_num--;
            }
            xSemaphoreGive(xMutex); // 用完释放锁
        }
        break;
    case KEY_RECORDING:
        key_status_value->audio_record = 1;
        break;
    case KEY_PIAL:
        key_status_value->audio_play = 1;
        break;
    default:
        key_status_value->ppt_status = 0;
        key_status_value->audio_record = 0;
        key_status_value->audio_play = 0;
        break;
    }
}
