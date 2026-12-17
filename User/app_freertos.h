#ifndef __APP_FREERTOS_H
#define __APP_FREERTOS_H

/**
 * @brief  FreeRTOS 五任务应用入口（按键/串口/LED七色/蜂鸣器/DHT11）
 * @note   在 main.c 的 DEMO_FREERTOS(8) 条件块中调用；内部启动调度器，不返回。
 */
void App_FreeRTOS_Init(void);

#endif /* __APP_FREERTOS_H */
