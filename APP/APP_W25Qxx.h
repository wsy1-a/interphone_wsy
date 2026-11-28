#ifndef APP_W25QXX_H
#define APP_W25QXX_H
#include "Int_w25Qxx.h"
#include "Int_INMP441.h"
#include "Int_MAX98357.h"
void APP_W25Q_Record(void);
void APP_W25Q_RecordStart(void);
void APP_W25Q_PlayStart(void);
uint8_t APP_W25Q_Readdata(void);
void APP_W25Q_Write_Rec_addr(void);
void APP_W25Q_Read_Rec_addr(void);

void APP_W25Q_TestID(void);
void APP_W25Q_DebugTest(void);
void APP_W25Q_DebugTest2(void);
#endif // APP_W25QXX_H
