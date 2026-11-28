#include "APP_W25Qxx.h"
#define REC_MAX_SIZE (480 * 1024) /* 想录 30 秒就 480KB，按需改 */
uint8_t page_buf[256] = {0};
uint32_t rec_addr = 0x00;
uint8_t w25q_rec_addr[4] = {0};
uint16_t page_len = 0;
static uint32_t play_addr = 0;
void APP_W25Q_Record(void)
{
    // 擦除需要的扇区;                      // 只擦一次

    while (Int_Inmp441_Buffered() > 0 && page_len < 256)
    {
        int32_t s32 = Int_Inmp441_ReadData();
        int16_t s16 = (int16_t)(s32 >> 8); // 见第3点
        page_buf[page_len++] = (s16 >> 8) & 0xFF;
        page_buf[page_len++] = s16 & 0xFF;
    }
    if (page_len == 256)
    {
        Int_W25Q_WriteData(rec_addr, page_buf, 256);
        rec_addr += 256; // 地址往后沿
        page_len = 0;
        memset(page_buf, 0, sizeof(page_buf));
    }
}

void APP_W25Q_RecordStart(void)
{
    for (uint32_t a = 0; a < REC_MAX_SIZE; a += 4096)
    {
        Int_W25Q_EraseSector(a, 0x20); /* 每 4KB 擦一个扇区 */
    }
    Int_W25Q_EraseSector(0x1FF000, 0x20);   /* ★ 保存 rec_addr 的扇区，必须先擦 */
    rec_addr = 0;
    page_len = 0;
}


/**
 * @brief 播放音频
 * 
 */
void APP_W25Q_PlayStart(void)
{
    play_addr = 0;
}

/* 返回 1 = 还在播，0 = 已播完 */
uint8_t APP_W25Q_Readdata(void)
{
    uint8_t data[256] = {0};

     /* 播到录完的位置了 */
    if (play_addr >= rec_addr){
         //防止断电---->上电------>播放（会读出rec_addr  这样再录音的话rec_addr就被污染了 声音在播放完的时候对这个变量清零）
        rec_addr = 0;   
        return 0;
    }      
        

    if (Int_Max98357_Free() < 128)   /* 队列快满，等功放吐一吐再读，别把采样挤丢 */
        return 1;

    Int_W25Q_Init();                 /* 借 PA15 当 flash CS（功放 WS 暂时断掉） */
    Int_W25Q_ReadData(play_addr, data, 256);  //一次只能读256
    Int_W25Q_DeInit();               /* 把 PA15 还给功放 I2S3 */
    play_addr += 256;
    int32_t play_data[128];
    for (int i = 0; i < 128; i++)
    {
        int16_t s16 = (int16_t)((data[2 * i] << 8) | data[2 * i + 1]);
        play_data[i] = (int32_t)s16 << 8;
    }

    //写入播放缓冲区 
    Int_Max98357_PushSamples(play_data, 128);
    return 1;
}

/**
 * @brief 保存录音的长度
 * 
 */
void APP_W25Q_Write_Rec_addr(void)
{
    uint32_t addr = 0x1FF000;   /* 2MB 芯片的最后一个扇区，从未写过的全新区 */
    w25q_rec_addr[0] = (rec_addr >> 24) & 0xFF;
    w25q_rec_addr[1] = (rec_addr >> 16) & 0xFF;
    w25q_rec_addr[2] = (rec_addr >> 8) & 0xFF;
    w25q_rec_addr[3] = rec_addr & 0xFF;
    Int_W25Q_WriteData(addr, w25q_rec_addr, 4);
}

/**
 * @brief 读取录音的长度
 * 
 */
void APP_W25Q_Read_Rec_addr(void)
{
    uint32_t addr = 0x1FF000;   /* 2MB 芯片的最后一个扇区，从未写过的全新区 */
    Int_W25Q_Init();                 /* 借 PA15 当 flash CS（功放 WS 暂时断掉） */
    Int_W25Q_ReadData(addr, w25q_rec_addr, 4);
    Int_W25Q_DeInit();               /* 把 PA15 还给功放 I2S3 */

    // 合并为rec_addr
    rec_addr = (w25q_rec_addr[0] << 24) | (w25q_rec_addr[1] << 16) | (w25q_rec_addr[2] << 8) | w25q_rec_addr[3];

}
