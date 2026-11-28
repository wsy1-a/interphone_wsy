#ifndef COM_TYPE_H
#define COM_TYPE_H
#include "gpio.h"
#include <stdio.h>
#define Device_ID 0x01
typedef struct 
{
    uint8_t device_id;
    uint8_t channel_num;
    uint8_t fun_num;
    int32_t *data;
    uint16_t crc_code;
}Intercom;


// 对讲机全局状态
typedef enum
{
    INTERCOM_IDLE = 0,        // 空闲待机：无收发，静音，等待按键/无线数据
    INTERCOM_RECV_LISTEN,     // 监听接收状态：持续轮询SI24R1，收到语音自动播放
    INTERCOM_TX_RECORD,       // 发射录音状态：PTT按下，INMP441采集音频分包发送
    INTERCOM_CMD_PROCESS,     // 指令处理状态：切换频道、音量、静音
    INTERCOM_AUDIO_RECORD,
    INTERCOM_AUDIO_PLAY       // 音频播放状态：接收缓存有数据，驱动PAM8403功放输出
}Intercom_StateTypeDef;

//按键分类
typedef enum
{
    KEY_NONE,
    KEY_PPT,
    KEY_ADD,
    KEY_SUB,
    KEY_RECORDING,
    KEY_PIAL
} Key_type;

// 按键状态值
typedef struct{
    uint8_t ppt_status;
    uint8_t channel_num;
    uint8_t fun_num;
    uint8_t volume;
    uint8_t audio_record;
    uint8_t audio_play;
}Key_status_value;

#endif // !COM_TYPE_H

