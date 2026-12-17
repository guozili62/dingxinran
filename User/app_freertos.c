/******************************************************************************
 * @file     app_freertos.c
 * @brief    FreeRTOS 五任务并发应用 —— 按键 / 串口 / LED七色 / 蜂鸣器响应 / DHT11
 * @note     配合 main.c 的 DEMO_FREERTOS(8) 使用；内核 FreeRTOS v9.0.0
 *
 * 五个任务（优先级数值越大越高）：
 *   Task_Key   优先级 4  每 20ms 轮询 K1/K2，按键事件投递到 xKeyQueue
 *   Task_USART 优先级 3  轮询串口 RXNE，解析 '1'~'4' 命令并回显
 *   Task_DHT   优先级 2  每 2s 读 DHT11，经互斥量保护的串口打印温湿度
 *   Task_LED   优先级 2  RGB 七色循环(红绿蓝黄品青白)，1s 一色
 *   Task_Beep  优先级 2  蜂鸣器响应：500ms 响 / 500ms 停节拍，可开关
 *
 * 交互设计（五个功能互不打架，都可实时生效）：
 *   串口命令： '1' 红灯亮+蜂鸣停   '2' 全灭+暂停循环
 *              '3' 蜂鸣器响应开   '4' 蜂鸣器关   '5' 恢复七色循环
 *   按  键：   K1(PA0) 暂停/恢复 LED 循环；K2(PC13) 蜂鸣器开/关切换
 *   DHT11 每 2s 独立打印，不受其它任务阻塞
 *
 * 资源共享：串口 TX 用互斥量 xPrintMutex 保护，避免打印与回显交叉。
 * 关键时序：SysTick 已交给 FreeRTOS 作系统节拍，DHT11 的微秒时序改用
 *           DWT->CYCCNT 内核周期计数器，绝不重配 SysTick。
 ******************************************************************************/
#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

#include "bsp_led.h"
#include "bsp_beep.h"
#include "bsp_key.h"

/*==================== 全局 RTOS 对象与共享状态 ====================*/
static SemaphoreHandle_t xPrintMutex;     /* 串口打印互斥量 */

/* 由串口任务写、LED/蜂鸣任务读的控制标志（单字节访问天然原子） */
static volatile uint8_t s_beep_enabled = 1u;  /* 蜂鸣器节拍开关 */
static volatile uint8_t s_led_paused   = 0u;  /* LED 循环暂停标志 */

/*==================== 串口底层(轮询发送，不占用中断) ====================*/
#define APP_USART_BRR   ((uint16_t)0x0271)   /* 72MHz / 115200 */

static void USART1_Init_115200(void)
{
    /* PA9=TX 复用推挽 50MHz(0xB)，PA10=RX 浮空输入(0x4) */
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_AFIOEN | RCC_APB2ENR_USART1EN;
    GPIOA->CRH &= ~((uint32_t)0xFF << 4);
    GPIOA->CRH |=  ((uint32_t)0x4B << 4);
    USART1->BRR = APP_USART_BRR;
    USART1->CR1 = (uint16_t)(USART_CR1_UE | USART_CR1_TE | USART_CR1_RE);
}

static void uart_send_char(uint16_t ch)
{
    while (!(USART1->SR & USART_SR_TXE)) { }
    USART1->DR = ch;
}

/* 互斥保护下的字符串发送（任务级调用） */
static void uart_print(const char *str)
{
    xSemaphoreTake(xPrintMutex, portMAX_DELAY);
    while (*str)
    {
        uart_send_char((uint16_t)*str++);
    }
    xSemaphoreGive(xPrintMutex);
}

/* 互斥保护下的 "前缀 + 数字 + 后缀" 打印 */
static void uart_print_num(const char *prefix, uint16_t num, const char *suffix)
{
    char buf[10];
    uint8_t i = 0u;

    xSemaphoreTake(xPrintMutex, portMAX_DELAY);
    while (*prefix) { uart_send_char((uint16_t)*prefix++); }

    if (num == 0u)
    {
        uart_send_char('0');
    }
    else
    {
        while (num > 0u) { buf[i++] = (char)('0' + (num % 10u)); num /= 10u; }
        while (i > 0u) { uart_send_char((uint16_t)buf[--i]); }
    }
    while (*suffix) { uart_send_char((uint16_t)*suffix++); }
    xSemaphoreGive(xPrintMutex);
}

/*==================== DHT11 驱动（DATA = PE6） ====================*/
#define DHT11_PORT      GPIOE
#define DHT11_PIN       GPIO_Pin_6
#define DHT11_CLK       RCC_APB2Periph_GPIOE
#define DHT11_OK        0u
#define DHT11_ERR       1u

typedef struct {
    uint8_t humi;        /* 湿度整数 %RH */
    uint8_t temp;        /* 温度整数 ℃ */
    uint8_t neg;         /* 0=正, 1=负 */
} DHT_Data;

/* DWT 周期计数器：以内核时钟计时，不占用 SysTick */
#define DWT_CR      (*(volatile uint32_t *)0xE0001000UL)
#define DWT_CYCCNT  (*(volatile uint32_t *)0xE0001004UL)
#define DEMCR       (*(volatile uint32_t *)0xE000EDFCUL)

static void dwt_init(void)
{
    DEMCR     |= (1UL << 24);      /* TRCENA */
    DWT_CYCCNT = 0UL;
    DWT_CR    |= 1UL;              /* 使能 CYCCNT */
}

static void dht_delay_us(uint32_t us)
{
    uint32_t start = DWT_CYCCNT;
    uint32_t ticks = us * (SystemCoreClock / 1000000UL);
    while ((DWT_CYCCNT - start) < ticks) { }
}

static void dht_delay_ms(uint32_t ms)
{
    while (ms--) { dht_delay_us(1000u); }
}

#define DHT_HIGH()   GPIO_SetBits(DHT11_PORT, DHT11_PIN)
#define DHT_LOW()    GPIO_ResetBits(DHT11_PORT, DHT11_PIN)
#define DHT_READ()   GPIO_ReadInputDataBit(DHT11_PORT, DHT11_PIN)

static void dht_io_in(void)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin   = DHT11_PIN;
    g.GPIO_Mode  = GPIO_Mode_IPU;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_PORT, &g);
}

static void dht_io_out(void)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin   = DHT11_PIN;
    g.GPIO_Mode  = GPIO_Mode_Out_PP;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_PORT, &g);
}

static void dht_gpio_config(void)
{
    RCC_APB2PeriphClockCmd(DHT11_CLK, ENABLE);
    dht_io_in();
    DHT_HIGH();
}

static uint8_t dht_wait(uint8_t level, uint16_t us)
{
    while (DHT_READ() != level)
    {
        dht_delay_us(1u);
        if (--us == 0u) { return 1u; }
    }
    return 0u;
}

static uint8_t dht_read_byte(void)
{
    uint8_t i, byte = 0u;
    for (i = 0u; i < 8u; i++)
    {
        dht_wait(0u, 100u);
        dht_wait(1u, 100u);
        dht_delay_us(40u);
        byte <<= 1;
        if (DHT_READ() != 0u) { byte |= 0x01u; }
    }
    return byte;
}

static uint8_t dht_read(DHT_Data *data)
{
    uint8_t buf[5], i, sum;

    /* 起始信号（20ms 拉低）放在临界区之外，避免长时间关中断影响系统节拍 */
    dht_io_out();
    DHT_LOW();
    vTaskDelay(pdMS_TO_TICKS(20u));       /* 用 RTOS 延时，任务让出 CPU */
    DHT_HIGH();
    dht_io_in();

    /* 仅把对时序敏感的响应检测 + 40bit 读取放进短临界区(~5ms) */
    taskENTER_CRITICAL();
    dht_delay_us(13u);
    if (dht_wait(0u, 100u) != 0u) { taskEXIT_CRITICAL(); return DHT11_ERR; }
    if (dht_wait(1u, 200u) != 0u) { taskEXIT_CRITICAL(); return DHT11_ERR; }
    if (dht_wait(0u, 200u) != 0u) { taskEXIT_CRITICAL(); return DHT11_ERR; }
    for (i = 0u; i < 5u; i++) { buf[i] = dht_read_byte(); }
    taskEXIT_CRITICAL();

    sum = (uint8_t)(buf[0] + buf[1] + buf[2] + buf[3]);
    if (sum != buf[4]) { return DHT11_ERR; }

    data->humi = buf[0];
    data->temp = (uint8_t)(buf[2] & 0x7Fu);
    data->neg  = (uint8_t)((buf[3] & 0x80u) ? 1u : 0u);
    return DHT11_OK;
}

/*==================== 任务 1：按键采集 ====================*/
static void Task_Key(void *arg)
{
    (void)arg;

    for (;;)
    {
        if (KEY1_PressEvent())       /* K1 = PA0：暂停/恢复 LED 循环 */
        {
            s_led_paused = (uint8_t)!s_led_paused;
        }
        if (KEY2_PressEvent())       /* K2 = PC13：蜂鸣器开/关切换 */
        {
            s_beep_enabled = (uint8_t)!s_beep_enabled;
            if (!s_beep_enabled) { BEEP_ALL_OFF(); }
        }
        vTaskDelay(pdMS_TO_TICKS(20u));   /* 20ms 周期，替代裸机空循环延时 */
    }
}

/*==================== 任务 2：串口命令处理 ====================*/
static void Task_USART(void *arg)
{
    uint8_t ch;
    (void)arg;

    for (;;)
    {
        if (USART1->SR & USART_SR_RXNE)
        {
            ch = (uint8_t)(USART1->DR & (uint16_t)0x00FF);  /* 读 DR 清 RXNE */
            switch (ch)
            {
                case '1':                                  /* 红灯 + 停蜂鸣 */
                    s_led_paused   = 1u;
                    LED_RGB(1, 0, 0);
                    s_beep_enabled = 0u; BEEP_ALL_OFF();
                    break;
                case '2':                                  /* 全灭 + 暂停循环 */
                    s_led_paused = 1u;
                    LED_RGB(0, 0, 0);
                    break;
                case '3':                                  /* 蜂鸣器响应开 */
                    s_beep_enabled = 1u;
                    break;
                case '4':                                  /* 蜂鸣器关 */
                    s_beep_enabled = 0u; BEEP_ALL_OFF();
                    break;
                case '5':                                  /* 恢复七色循环 */
                    s_led_paused = 0u;
                    break;
                default:
                    break;
            }
            uart_send_char(ch);                            /* 回显 */
        }
        vTaskDelay(pdMS_TO_TICKS(5u));                      /* 5ms 轮询 */
    }
}

/*==================== 任务 3：DHT11 采集打印 ====================*/
static void Task_DHT(void *arg)
{
    DHT_Data dht;
    uint8_t ret;
    (void)arg;

    vTaskDelay(pdMS_TO_TICKS(2000u));       /* 上电越过传感器初始化期 */
    uart_print("\r\n=== FreeRTOS 5-TASK DEMO (115200 8-N-1) ===\r\n");
    uart_print("DHT11 DATA=PE6. Cmd:1=Red 2=Off 3=BeepOn 4=BeepOff 5=Cycle\r\n");

    for (;;)
    {
        ret = dht_read(&dht);
        if (ret == DHT11_OK)
        {
            uart_print_num("Humidity: ",  dht.humi, " %RH, ");
            uart_print_num("Temperature: ", dht.temp,
                           dht.neg ? " C (neg)\r\n" : " C\r\n");
        }
        else
        {
            uart_print("DHT11 read error, check wiring.\r\n");
        }
        vTaskDelay(pdMS_TO_TICKS(2000u));   /* >=2s 通信间隔，非阻塞 */
    }
}

/*==================== 任务 4：LED 七色灯循环 ====================*/
static void Task_LED(void *arg)
{
    /* 七种组合：红 绿 蓝 黄 品红 青 白 */
    static const uint8_t colors[7][3] = {
        {1,0,0}, {0,1,0}, {0,0,1}, {1,1,0},
        {1,0,1}, {0,1,1}, {1,1,1}
    };
    uint8_t i = 0u;
    (void)arg;

    for (;;)
    {
        if (!s_led_paused)
        {
            LED_RGB(colors[i][0], colors[i][1], colors[i][2]);
            i = (uint8_t)((i + 1u) % 7u);
        }
        vTaskDelay(pdMS_TO_TICKS(1000u));
    }
}

/*==================== 任务 5：蜂鸣器响应 ====================*/
static void Task_Beep(void *arg)
{
    uint8_t on = 0u;
    (void)arg;

    for (;;)
    {
        if (s_beep_enabled)
        {
            on = (uint8_t)!on;
            if (on) { BEEP_ALL_ON(); } else { BEEP_ALL_OFF(); }
            vTaskDelay(pdMS_TO_TICKS(500u));   /* 500ms 响 / 500ms 停 */
        }
        else
        {
            BEEP_ALL_OFF();
            vTaskDelay(pdMS_TO_TICKS(50u));    /* 关闭时低频检查开关 */
        }
    }
}

/*==================== 应用入口：由 main.c 的示例8调用 ====================*/
void App_FreeRTOS_Init(void)
{
    /* 1. 外设初始化 */
    LED_GPIO_Config();
    BEEP_GPIO_Config();
    KEY_GPIO_Config();
    USART1_Init_115200();
    dht_gpio_config();
    dwt_init();

    LED_RGB(0, 0, 0);
    BEEP_ALL_OFF();

    /* 2. RTOS 对象 */
    xPrintMutex = xSemaphoreCreateMutex();

    /* 3. 创建五个任务 */
    xTaskCreate(Task_Key,   "KEY",   128u, NULL, 4u, NULL);
    xTaskCreate(Task_USART, "USART", 192u, NULL, 3u, NULL);
    xTaskCreate(Task_DHT,   "DHT11", 256u, NULL, 2u, NULL);
    xTaskCreate(Task_LED,   "LED",   128u, NULL, 2u, NULL);
    xTaskCreate(Task_Beep,  "BEEP",  128u, NULL, 2u, NULL);

    /* 4. 启动调度器（成功则不会返回） */
    vTaskStartScheduler();

    /* 堆内存不足导致调度器启动失败时死循环 */
    for (;;) { }
}

/*------------------------------- END ---------------------------------*/
