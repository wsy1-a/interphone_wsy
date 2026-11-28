#include "APP_talkback_main.h"
#include "Int_MAX98357.h"
#include "APP_W25Qxx.h"
#include <stdio.h>

uint8_t tb_state = INTERCOM_IDLE;
int32_t Load_data[SAMPLES_PER_PACKET] = {0}; // 接收到的音频数据
uint8_t rxbuf[32] = {0};

void APP_tb_state_mach(Intercom *intercom_data, Key_status_value *key_status_value)
{
    static uint8_t rx_initialized = 0;
    static uint8_t tx_initialized = 0;
    static uint8_t w25q_initialized = 0;
    static uint8_t play_initialized = 0;


    printf("tb_state:%d\n", tb_state);
    switch (tb_state)
    {
    case INTERCOM_IDLE:
        // 判断按键状态  有按键变化第一时间切换状态
        if (key_status_value->ppt_status)
        {
            Int_Inmp441_Clear_Fifo();
            tb_state = INTERCOM_TX_RECORD;
            rx_initialized = 0;
            tx_initialized = 0;
            break;
        }
        else if (key_status_value->audio_record)
        {
            tb_state = INTERCOM_AUDIO_RECORD;
            rx_initialized = 0;
            tx_initialized = 0;
            break;
        }
        else if (key_status_value->audio_play)
        {
            tb_state = INTERCOM_AUDIO_PLAY;
            rx_initialized = 0;
            tx_initialized = 0;
            break;
        }
        /* 进入接收模式 / 关麦克风 / 接收数据 */
        if (!rx_initialized)
        {
            Int_SI24R1_Init_R();
            rx_initialized = 1;
        }

        // 一次性把无线模块队列里的包全部取完，避免每 5ms 只收 1 包跟不上发送端
        for (uint8_t pkt = 0; pkt < 8; pkt++)
        {
            if (Int_SI24R1_RxPacket(rxbuf) != 0)
                break; // 队列空了，退出
            if (APP_nRF_aysData(rxbuf, intercom_data, Load_data))
            {
                Int_Max98357_PushSamples(Load_data, SAMPLES_PER_PACKET);
            }
        }

        break;

    case INTERCOM_TX_RECORD:
        // 如果 ppt 按键放开
        if (key_status_value->ppt_status == 0)
        {
            tb_state = INTERCOM_IDLE;
        }
        if (!tx_initialized)
        {
            Int_SI24R1_Init_T();
            tx_initialized = 1;
        }
        /* 每轮最多发 8 包就返回，每个包中有13采样  走 vTaskDelay(1) 让出 CPU 给按键扫描任务。 */
        for (uint8_t pkt = 0; pkt < 8 && Int_Inmp441_Buffered() >= SAMPLES_PER_PACKET; pkt++)
        {
            uint8_t send_buf[32] = {0};
            if (APP_nRF_DataPack(intercom_data, send_buf))
            {
                Int_SI24R1_TxPacket(send_buf);
            }
        }
        break;

    // 录音
    case INTERCOM_AUDIO_RECORD:
        // 按下ppt按键取消录音
        if (key_status_value->ppt_status)
        {
            // 保存录音长度
            APP_W25Q_Write_Rec_addr();
            Int_W25Q_DeInit();
            w25q_initialized = 0;
            tb_state = INTERCOM_IDLE;
            break;
        }
        else if (!w25q_initialized) // 是不是第一次初始化 如果是就初始化 如果不是就不要初始了
        {
            Int_W25Q_Init();
            // APP_W25Q_TestID();
            APP_W25Q_RecordStart(); // 擦写准备
            // APP_W25Q_DebugTest2();
            Int_Inmp441_Clear_Fifo();
            w25q_initialized = 1;
        }

        // 写数据
        APP_W25Q_Record();
        break;

    // 播放
    case INTERCOM_AUDIO_PLAY:
        // 推出播放
        if (key_status_value->ppt_status)
        {
            tb_state = INTERCOM_IDLE;
            play_initialized = 0;
            break;
        }
        if (!play_initialized)
        {
            APP_W25Q_PlayStart(); /* 从头播：play_addr 归零 */
            // 读取录音长度
            APP_W25Q_Read_Rec_addr();
            play_initialized = 1;
        }
        /* 读一页并推进功放队列；返回 0 表示播完，回 IDLE */
        if (!APP_W25Q_Readdata())
        {
            tb_state = INTERCOM_IDLE;
            play_initialized = 0;
        }
        break;
    default:
        break;
    }
}
