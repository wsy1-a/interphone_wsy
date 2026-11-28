#include "APP_show.h"
extern SemaphoreHandle_t xMutex;
void APP_show_init(void)
{
    OLED_Init();
    OLED_ColorTurn(0);
    OLED_DisplayTurn(0);
    OLED_Clear();
    //频道:
    OLED_ShowChinese(0,0,1,16);  
    OLED_ShowChinese(16,0,2,16);   
    OLED_ShowChar(32,0,':',16);
    //频率:
    OLED_ShowChinese(0,16,1,16);  
    OLED_ShowChinese(16,16,3,16);
    OLED_ShowChar(32,16,':',16);   
    //电量:
    OLED_ShowChinese(0,32,4,16);  
    OLED_ShowChinese(16,32,5,16);
    OLED_ShowChar(32,32,':',16); 
    //状态:
    OLED_ShowChinese(0,48,6,16);  
    OLED_ShowChinese(16,48,7,16);
    OLED_ShowChar(32,48,':',16); 

    OLED_Refresh();

}

void APP_show_Real_time(Intercom *Intercom_data,Key_status_value key_status_value){
    char channel_num[3] = {0};
    if(xSemaphoreTake(xMutex, portMAX_DELAY) == pdTRUE){
        sprintf(channel_num,"%d",Intercom_data->channel_num);
        xSemaphoreGive(xMutex); // 用完释放锁
    }

    OLED_ShowString(48,0,(uint8_t *)channel_num,16);

    //频率
    OLED_ShowString(48,16,"2440Mhz",16);

    //电量
    OLED_ShowString(48,32,"100%",16);

    //状态
    if (key_status_value.ppt_status)
    {
        OLED_ShowChinese(48,48,10,16);
        OLED_ShowChinese(64,48,11,16);
    }
    else{
        OLED_ShowChinese(48,48,8,16);
        OLED_ShowChinese(64,48,9,16);
    }
    
    
    OLED_Refresh();
}

