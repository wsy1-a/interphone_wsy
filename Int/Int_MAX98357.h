#ifndef INT_MAX98357_H
#define INT_MAX98357_H

#include "i2s.h"
#include <stdint.h>

/* 初始化 MAX98357 功放 (I2S3 作为主机发送) */
void Int_Max98357_Init(void);

/* 接收任务调用：把一包采样推进播放队列 */
void Int_Max98357_PushSamples(const int32_t *samples, uint16_t n);

/* 播放队列剩余空位 */
uint16_t Int_Max98357_Free(void);

#endif /* INT_MAX98357_H */
