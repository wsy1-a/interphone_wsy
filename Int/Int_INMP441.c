#include "Int_INMP441.h"
/* ------------------------------------------------------------------------- */
/* 环形缓冲区：RX 中断往里写 (生产者)，TX 中断往外读 (消费者)。                */
/* 两个 I2S 都用同一个 PLLI2S 时钟、同样的分频，8kHz 完全同步、不会漂移，      */
/* 所以这个缓冲区只需要很小就能稳定工作。                                      */
/* ------------------------------------------------------------------------- */
#define FIFO_SIZE  1024                    /* 必须是 2 的幂 */
#define FIFO_MASK  (FIFO_SIZE - 1)

static volatile int32_t  fifo[FIFO_SIZE];
static volatile uint16_t fifo_head = 0;    /* 写位置，只有 RX 中断修改 */
static volatile uint16_t fifo_tail = 0;    /* 读位置，只有 TX 中断修改 */

/* 一帧 I2S = 左声道 + 右声道；24 位格式下每个声道拆成 2 个 16 位半字，
   HAL_I2S_Receive_IT 的缓冲区是 uint16_t*，Size=2 -> 共 4 个半字 */
static uint16_t rx_buf[4];

/* 向缓冲区写入一个采样 (由 RX 中断调用) */
static void Fifo_Push(int32_t s)
{
    uint16_t next = (uint16_t)((fifo_head + 1) & FIFO_MASK);
    if (next != fifo_tail) {               /* 未满才写入；满了丢弃新采样 */
        fifo[fifo_head] = s;
        fifo_head = next;
    }
}

int32_t Int_Inmp441_ReadData(void)
{
    if (fifo_head == fifo_tail) {          /* 空 -> 静音 */
        return 0;
    }
    int32_t s = fifo[fifo_tail];
    fifo_tail = (uint16_t)((fifo_tail + 1) & FIFO_MASK);
    return s;
}

uint16_t Int_Inmp441_Buffered(void)
{
    return (uint16_t)((fifo_head - fifo_tail) & FIFO_MASK);
}

void Int_Inmp441_Init(void)
{
    /* 启动第一次接收，之后由 HAL_I2S_RxCpltCallback 持续接收 */
    HAL_I2S_Receive_IT(&hi2s2, rx_buf, 2);
}

/* I2S2 接收完成回调：把左声道采样写入缓冲区并继续接收 */
void HAL_I2S_RxCpltCallback(I2S_HandleTypeDef *hi2s)
{
    if (hi2s == &hi2s2) {
        uint16_t hi = rx_buf[0];
        uint16_t lo = rx_buf[1] & 0xFF;
        /* INMP441 的 L/R 脚接地时，声音出现在左声道 (rx_buf[0]/[1]) */
        int32_t s  = (int32_t)(((uint32_t)hi << 8) | lo);
        s = (s << 8) >> 8;   /* 符号扩展回 32 位 */
        Fifo_Push(s);
        HAL_I2S_Receive_IT(&hi2s2, rx_buf, 2);
    }
}

/* I2S2 过载（读慢了丢帧）后自动重启接收，避免中断被 HAL 永久关闭 */
void HAL_I2S_ErrorCallback(I2S_HandleTypeDef *hi2s)
{
    if (hi2s == &hi2s2)
    {
        HAL_I2S_Receive_IT(&hi2s2, rx_buf, 2);
    }
}


void Int_Inmp441_Clear_Fifo(void){
    fifo_head = 0;
    fifo_tail = 0;
    memset((void *)fifo,0,sizeof(fifo));
}
