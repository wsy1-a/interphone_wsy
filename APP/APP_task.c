#include "APP_task.h"
#include "APP_show.h"
Intercom Intercom_data;
Key_status_value key_status_value;
// 启动任务
#define START_TASK_STACL1 256
#define START_TASK_PRIORITY1 10
TaskFunction_t App_Task_Handle;
void App_Task_Start(void *args);

// 主状态机任务
#define START_TASK_STACL3 512
#define START_TASK_PRIORITY3 8
TaskFunction_t App_Task_tbmain_Handle;
void App_Task_tbmain(void *args);

// 按键处理任务
#define START_TASK_STACL4 256
#define START_TASK_PRIORITY4 7
TaskFunction_t App_Task_keyOper_Handle;
void App_Task_keyOper(void *args);

// 显示任务
#define START_TASK_STACL5 512
#define START_TASK_PRIORITY5 7
TaskFunction_t App_Task_OLED_Handle;
void App_Task_OLED(void *args);


//独立看门狗
#define START_TASK_STACL6 256
#define START_TASK_PRIORITY6 11
TaskFunction_t App_Task_IWDG_Handle;
void App_Task_IWDG(void *args);


// 创建互斥量句柄
SemaphoreHandle_t xMutex;

void App_Task_Init(void)
{
    xMutex = xSemaphoreCreateMutex();   // 调度器启动前创建互斥量
    //创建启动任务
    xTaskCreate(
        (TaskFunction_t)App_Task_Start,
        (char *)"App_Task_Handle",
        (configSTACK_DEPTH_TYPE)START_TASK_STACL1,
        (void *)NULL,
        (UBaseType_t)START_TASK_PRIORITY1,
        (TaskHandle_t *)&App_Task_Handle);

    vTaskStartScheduler();

}

void App_Task_Start(void *args)
{
    taskENTER_CRITICAL();
    xTaskCreate(
        (TaskFunction_t)App_Task_tbmain,
        (char *)"App_Task_tbmain_Handle",
        (configSTACK_DEPTH_TYPE)START_TASK_STACL3,
        (void *)NULL,
        (UBaseType_t)START_TASK_PRIORITY3,
        (TaskHandle_t *)&App_Task_tbmain_Handle);

    xTaskCreate(
        (TaskFunction_t)App_Task_keyOper,
        (char *)"App_Task_keyOper_Handle",
        (configSTACK_DEPTH_TYPE)START_TASK_STACL4,
        (void *)NULL,
        (UBaseType_t)START_TASK_PRIORITY4,
        (TaskHandle_t *)&App_Task_keyOper_Handle);

    xTaskCreate(
        (TaskFunction_t)App_Task_OLED,
        (char *)"App_Task_OLED_Handle",
        (configSTACK_DEPTH_TYPE)START_TASK_STACL5,
        (void *)NULL,
        (UBaseType_t)START_TASK_PRIORITY5,
        (TaskHandle_t *)&App_Task_OLED_Handle);

    //独立看门狗
    xTaskCreate(
        (TaskFunction_t)App_Task_IWDG,
        (char *)"App_Task_IWDG_Handle",
        (configSTACK_DEPTH_TYPE)START_TASK_STACL6,
        (void *)NULL,
        (UBaseType_t)START_TASK_PRIORITY6,
        (TaskHandle_t *)&App_Task_IWDG_Handle);

    taskEXIT_CRITICAL();
    vTaskDelete(NULL);
}



/**
 * @brief 主状态机
 * 
 * @param args 
 */
void App_Task_tbmain(void *args)
{
    // 初始化对讲信息
    APP_nRF_Init(&Intercom_data);
    // 进入接收模式
    Int_SI24R1_Init_R();
    while (1)
    {
        /* code */
        APP_tb_state_mach(&Intercom_data,&key_status_value);
        vTaskDelay(1);
    }

}

/**
 * @brief  按键处理任务
 * 
 * @param args 
 */
void App_Task_keyOper(void *args)
{   
    APP_key_oper_Init(&key_status_value);
    while (1)
    {
        APP_key_oper_scan(&key_status_value,&Intercom_data);
        vTaskDelay(18);
    }

}

char task_buf[512];
// 显示任务
void App_Task_OLED(void *args)
{
	APP_show_init();
    while (1) 
    {
        /* code */
        APP_show_Real_time(&Intercom_data,key_status_value);
        // vTaskList(task_buf);
        // printf("====Task List====\r\n%s\r\n", task_buf);
        vTaskDelay(20);
    }
    
}


// 独立看门狗  时钟位 32khz 差不多512ms要喂一次狗
void App_Task_IWDG(void *args){

    TickType_t xLastWakeTime = xTaskGetTickCount();
    HAL_IWDG_Refresh(&hiwdg); 
    while (1)
    {
        /* code */
        HAL_IWDG_Refresh(&hiwdg);
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(300));   // 严格 1 s 周期
    }
    
}

