#include "Int_MAX98357.h"

/* ------------------------------------------------------------------------- */
/* 播放环形缓冲区：接收任务往里写 (生产者)，I2S3 发送中断往外读 (消费者)。      */
/* I2S3 按 8kHz 发送，与麦克风 I2S2 同源时钟，稳定不漂移。                     */
/* ------------------------------------------------------------------------- */
#define PLAY_FIFO_SIZE  2048                 /* 必须是 2 的幂 */
#define PLAY_FIFO_MASK  (PLAY_FIFO_SIZE - 1)

static volatile int32_t  play_fifo[PLAY_FIFO_SIZE];
static volatile uint16_t play_head = 0;      /* 写位置，接收任务修改 */
static volatile uint16_t play_tail = 0;      /* 读位置，I2S3 发中断修改 */

/* 一帧 I2S = 左声道 + 右声道 */
static uint16_t tx_buf[2];

/* 软件音量增益：人声太小就调大这个值。
   1 = 原声，4 ≈ +12dB，8 ≈ +18dB，超过 8 容易削波破音。 */
#define AUDIO_GAIN  4

/* 接收任务调用：把一包采样推进播放队列（满了就丢弃） */
void Int_Max98357_PushSamples(const int32_t *samples, uint16_t n)
{
    for (uint16_t i = 0; i < n; i++)
    {
        uint16_t next = (uint16_t)((play_head + 1) & PLAY_FIFO_MASK);
        if (next == play_tail) break;        /* 满 -> 丢弃剩余 */
        play_fifo[play_head] = samples[i];
        play_head = next;
    }
}

/* 播放队列还剩多少空位（供回放任务判断能不能再往里塞一页） */
uint16_t Int_Max98357_Free(void)
{
    return (uint16_t)((play_tail - play_head - 1) & PLAY_FIFO_MASK);
}

/* 取出一个采样 (由 I2S3 发送中断调用)，空时返回静音 */
static int32_t Play_Pop(void)
{
    if (play_head == play_tail) return 0;
    int32_t s = play_fifo[play_tail];
    play_tail = (uint16_t)((play_tail + 1) & PLAY_FIFO_MASK);
    return s;
}

void Int_Max98357_Init(void)
{
    /* 拉高 SD 脚让功放开机（低电平=关断，高电平=工作）。*/
    HAL_GPIO_WritePin(MAX_98357_SD_GPIO_Port, MAX_98357_SD_Pin, GPIO_PIN_SET);

    /* 功放从上电到能出声需要一点时间，稍微等一下 */
    HAL_Delay(10);

    /* 先发送一帧静音，之后由 HAL_I2S_TxCpltCallback 持续发送 */
    tx_buf[0] = 0;
    tx_buf[1] = 0;
    HAL_I2S_Transmit_IT(&hi2s3, tx_buf, 2);
}

/* I2S3 发送完成回调：从播放缓冲区取采样，填满下一帧并继续发送 */
void HAL_I2S_TxCpltCallback(I2S_HandleTypeDef *hi2s)
{
    if (hi2s == &hi2s3) {
        int32_t s   = Play_Pop();
        int16_t s16 = (int16_t)(s >> 8);     /* 24 位对齐 -> 16 位 */

        /* 软件增益 + 削波保护，避免乘完溢出变成爆音 */
        int32_t g = (int32_t)s16 * AUDIO_GAIN;
        if (g >  32767) g =  32767;
        if (g < -32768) g = -32768;

        /* MAX98357 是单声道功放，把同一个采样同时送到左右声道 */
        tx_buf[0] = (uint16_t)(int16_t)g;
        tx_buf[1] = (uint16_t)(int16_t)g;
        HAL_I2S_Transmit_IT(&hi2s3, tx_buf, 2);
    }
}
