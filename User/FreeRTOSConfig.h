#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/*======================================================================
 * FreeRTOSConfig.h —— 野火「指南者」STM32F103VET6 (Cortex-M3, 72MHz)
 * FreeRTOS 内核：v9.0.0，源码位于工程根目录 FreeRTOS/
 *
 * 本工程用 DEMO_SELECT==DEMO_FREERTOS(8) 运行五个并发任务：
 *   按键 / 串口 / LED七色循环 / 蜂鸣器响应 / DHT11
 *======================================================================*/

#define configUSE_PREEMPTION                1
#define configUSE_TIME_SLICING              1
#define configUSE_IDLE_HOOK                 0
#define configUSE_TICK_HOOK                 0
#define configCPU_CLOCK_HZ                  ( 72000000UL )
#define configTICK_RATE_HZ                  ( ( TickType_t ) 1000 )
#define configMAX_PRIORITIES                ( 6 )
#define configMINIMAL_STACK_SIZE            ( ( uint16_t ) 128 )
#define configTOTAL_HEAP_SIZE               ( ( size_t ) ( 20 * 1024 ) )
#define configMAX_TASK_NAME_LEN             ( 16 )
#define configUSE_TRACE_FACILITY            0
#define configUSE_16_BIT_TICKS              0
#define configIDLE_SHOULD_YIELD             1

/* 互斥量（串口打印互斥、共享状态保护） */
#define configUSE_MUTEXES                   1
#define configUSE_RECURSIVE_MUTEXES         0
#define configUSE_COUNTING_SEMAPHORES       0
#define configQUEUE_REGISTRY_SIZE           0

/* 动态内存分配 */
#define configSUPPORT_STATIC_ALLOCATION     0
#define configSUPPORT_DYNAMIC_ALLOCATION    1

/* 协程 / 软件定时器（不使用） */
#define configUSE_CO_ROUTINES               0
#define configMAX_CO_ROUTINE_PRIORITIES     ( 2 )
#define configUSE_TIMERS                    0

/* 需要的 API */
#define INCLUDE_vTaskPrioritySet            1
#define INCLUDE_uxTaskPriorityGet           1
#define INCLUDE_vTaskDelete                 1
#define INCLUDE_vTaskCleanUpResources       0
#define INCLUDE_vTaskSuspend                1
#define INCLUDE_vTaskDelayUntil             1
#define INCLUDE_vTaskDelay                  1

/*-----------------------------------------------------------
 * Cortex-M3 中断优先级（NVIC 采用 PriorityGroup_4：4 位抢占位）
 * 凡是在 ISR 里调用 FreeRTOS API 的外设，其中断优先级数值必须
 * >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY (这里为 5)。
 *-------------------------------------------------------------------*/
#define configPRIO_BITS                     4
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY       15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY  5

#define configKERNEL_INTERRUPT_PRIORITY \
        ( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS) )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY \
        ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS) )

/*
 * 把内核 port.c 中的 xPortSysTickHandler / vPortSVCHandler /
 * xPortPendSVHandler 重定向到启动文件的 SysTick_Handler / SVC_Handler /
 * PendSV_Handler，避免与 stm32f10x_it.c 的同名空函数重复定义。
 * stm32f10x_it.c 中这三个空函数已用 #if 0 屏蔽。
 */
#define xPortSysTickHandler   SysTick_Handler
#define vPortSVCHandler       SVC_Handler
#define xPortPendSVHandler    PendSV_Handler

/* 断言：便于发现优先级配置错误 */
#define configASSERT( x )   if( ( x ) == 0 ) { taskDISABLE_INTERRUPTS(); for( ;; ); }

#endif /* FREERTOS_CONFIG_H */
