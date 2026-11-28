#include "Int_key.h"

Key_type Int_key_scan(void)
{
    if (READPPT() == GPIO_PIN_RESET)
    {
        vTaskDelay(15);
        // 确认按下
        if (READPPT() == GPIO_PIN_RESET) // 长按
        {
            return KEY_PPT;
        }
        if (READPPT() == GPIO_PIN_SET)
        {
            return KEY_NONE;
        }
    }
    

    if (READADD() == GPIO_PIN_RESET)
    {
        vTaskDelay(15);
        // 确认按下
        if (READADD() == GPIO_PIN_RESET)
        {
            // 等待抬起
            while (READADD() == GPIO_PIN_RESET)
            {
                ;
            }
            return KEY_ADD;
        }
    }

    if (READSUB() == GPIO_PIN_RESET)
    {
        vTaskDelay(15);
        // 确认按下
        if (READSUB() == GPIO_PIN_RESET)
        {
            // 等待抬起
            while (READSUB() == GPIO_PIN_RESET)
            {
                ;
            }
            return KEY_SUB;
        }
    }

    // 长按录音  按1下播放录音
    if (READFC() == GPIO_PIN_RESET)
    {
        uint32_t start = xTaskGetTickCount();
        vTaskDelay(15);
        if (READFC() == GPIO_PIN_RESET)
        {
            // 确认按下
            while (READFC() == GPIO_PIN_RESET);  //等待抬起
            if (xTaskGetTickCount() - start > 1000)
            {
                return KEY_RECORDING;
            }

            return KEY_PIAL;
        }


    }

    return KEY_NONE;
}
