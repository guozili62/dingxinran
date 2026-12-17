/******************************************************************************
  * @file     main.c
  * @brief    五个示例合并版 —— 通过顶部的 DEMO_SELECT 宏选择运行哪一个
  *
  *   DEMO_KEY          原 key.c   —— K1/K2 双按钮 + RGB + TIM2 间断蜂鸣
  *   DEMO_RGB          原 rgb.c   —— RGB 七色流水灯
  *   DEMO_SOS          原 sos.c   —— 摩尔斯 SOS 求救蜂鸣
  *   DEMO_BEEP_TIM     原 main.c  —— TIM2 1ms 中断驱动的间断蜂鸣
  *   DEMO_KB_BEEP_TIM  【新增示例5】复位常响常亮 / K1灭LED / K2间断响(定时器)
  *   DEMO_DHT11_USART  【新增示例7】DHT11 温湿度经 USART1 每 2s 打印一次
  *   DEMO_FREERTOS     【新增示例8】FreeRTOS 五任务并发版：
  *                       按键 / 串口 / LED七色循环 / 蜂鸣器响应 / DHT11
  *
  * 用法：修改下面的 DEMO_SELECT 宏，只重新编译 main.c 即可切换示例。
  *      本文件同一时刻只编译一个 main()，不会产生多重定义。
  *      原 key.c / rgb.c / sos.c 保留在磁盘作为备份，不参与工程编译。
  *
  * 说明：示例 5 为本次新增，仅使用工程已有的 bsp_led / bsp_beep / bsp_key /
  *      bsp_tim 接口实现，未改动本文件夹中的任何其他文件。
  ******************************************************************************/
#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_beep.h"
#include "bsp_key.h"
#include "bsp_tim.h"
#include "bsp_delay.h"

/*---------------------- 示例选择：改这一行即可切换 ----------------------*/
#define DEMO_KEY          1
#define DEMO_RGB          2
#define DEMO_SOS          3
#define DEMO_BEEP_TIM     4
#define DEMO_KB_BEEP_TIM  5   /* 本次新增：复位常响常亮 / K1灭LED / K2间断响 */
#define DEMO_USART_ECHO   6   /* 示例6：USART1 串口命令控制 红灯/蜂鸣器（调试助手发1/2/3/4） */
#define DEMO_DHT11_USART  7   /* 示例7：DHT11 温湿度经 USART1 打印，DATA=PE6 */
#define DEMO_FREERTOS     8   /* 示例8（本次新增）：FreeRTOS 五任务并发：按键/串口/LED七色/蜂鸣器/DHT11 */

#ifndef DEMO_SELECT
#define DEMO_SELECT     DEMO_FREERTOS     /* <== 在这里选择要运行的示例（默认运行 FreeRTOS 五任务版） */
#endif
/*----------------------------------------------------------------------*/

#if (DEMO_SELECT != DEMO_KEY) && (DEMO_SELECT != DEMO_RGB) && \
    (DEMO_SELECT != DEMO_SOS) && (DEMO_SELECT != DEMO_BEEP_TIM) && \
    (DEMO_SELECT != DEMO_KB_BEEP_TIM) && (DEMO_SELECT != DEMO_USART_ECHO) && \
    (DEMO_SELECT != DEMO_DHT11_USART) && (DEMO_SELECT != DEMO_FREERTOS)
#error "DEMO_SELECT 必须是 DEMO_KEY / DEMO_RGB / DEMO_SOS / DEMO_BEEP_TIM / DEMO_KB_BEEP_TIM / DEMO_USART_ECHO / DEMO_DHT11_USART / DEMO_FREERTOS 之一"
#endif


/*======================================================================*
 * 示例 1：原 key.c
 *   野火「指南者」—— K1 / K2 双按钮 + TIM2 中断驱动的间断蜂鸣器
 *
 *   1. 按下 RESET（NRST）复位后：
 *        RGB 三个 LED 常亮；
 *        蜂鸣器由 TIM2 更新中断控制，响 500 ms / 停 500 ms 循环间断发声。
 *   2. 按下 K1（KEY1，PA0）：LED 全部熄灭（蜂鸣器不受影响，继续间断响）。
 *   3. 按下 K2（KEY2，PC13）：蜂鸣器彻底停止，TIM2 中断不再把它打开
 *      （LED 不受影响）。
 *
 *   节奏修改：改 bsp_tim.h 中的 BEEP_ON_MS / BEEP_OFF_MS 即可。
 *   注意：按键消抖仍用空循环，不依赖 bsp_delay.c（SysTick）。
 *======================================================================*/
#if (DEMO_SELECT == DEMO_KEY)
int main(void)
{
    /* 各模块自初始化 */
    LED_GPIO_Config();
    BEEP_GPIO_Config();
    KEY_GPIO_Config();

    /* 复位后初始状态：RGB 全亮 + 蜂鸣器间断响 */
    LED_RGB(1, 1, 1);
    BEEP_TIM_Interrupt_Config();     /* TIM2 1ms 中断，启动 500ms 响 / 500ms 停 */

    /* 一个主循环同时轮询两个按键，互不干扰 */
    while (1)
    {
        if (KEY1_PressEvent())       /* K1：只灭 LED */
        {
            LED_RGB(0, 0, 0);
        }

        if (KEY2_PressEvent())       /* K2：彻底关蜂鸣器（中断不再打开） */
        {
            BEEP_TIM_BeepStop();
        }
    }
}
#endif /* DEMO_KEY */


/*======================================================================*
 * 示例 2：原 rgb.c
 *   RGB 三色 LED 循环点亮：红 -> 绿 -> 蓝 -> 黄 -> 品红 -> 青 -> 白
 *
 *   注：原文件里的简易毫秒延时改名为 RGB_Delay_ms，
 *       避免与 bsp_delay.h 中声明的 Delay_ms 重名冲突，逻辑完全不变。
 *======================================================================*/
#if (DEMO_SELECT == DEMO_RGB)

/* 简易毫秒级延时（72MHz 主频下粗略延时；精确场合请用 SysTick） */
static void RGB_Delay_ms(uint32_t ms)
{
    volatile uint32_t i;
    while (ms--)
    {
        for (i = 0; i < 7200; i++)
        {
            __NOP();
        }
    }
}

int main(void)
{
    LED_GPIO_Config();

    while (1)
    {
        LED_RGB(1, 0, 0);   /* 红 */
        RGB_Delay_ms(1000);

        LED_RGB(0, 1, 0);   /* 绿 */
        RGB_Delay_ms(1000);

        LED_RGB(0, 0, 1);   /* 蓝 */
        RGB_Delay_ms(1000);

        LED_RGB(1, 1, 0);   /* 红 + 绿 -> 黄色 */
        RGB_Delay_ms(1000);

        LED_RGB(1, 0, 1);   /* 红 + 蓝 -> 品红 */
        RGB_Delay_ms(1000);

        LED_RGB(0, 1, 1);   /* 绿 + 蓝 -> 青色 */
        RGB_Delay_ms(1000);

        LED_RGB(1, 1, 1);   /* 红 + 绿 + 蓝 -> 白色 */
        RGB_Delay_ms(1000);
    }
}
#endif /* DEMO_RGB */


/*======================================================================*
 * 示例 3：原 sos.c
 *   SOS 求救信号蜂鸣器（标准摩尔斯电码 ... --- ...）
 *
 *   标准摩尔斯时序（1 个时间单位 = 100ms）：
 *       点   = 1 单位 (100ms)
 *       划   = 3 单位 (300ms)
 *       符号间隔 = 1 单位 (100ms)
 *       字母间隔 = 3 单位 (300ms)
 *       单词间隔 = 7 单位 (700ms)
 *   音调：约 2.5kHz 方波（半周期 200us），无源/有源蜂鸣器都能响
 *   引脚：同时驱动 PA8(指南者) 和 PC0(霸道)，兼容两种野火板
 *======================================================================*/
#if (DEMO_SELECT == DEMO_SOS)

/* 标准摩尔斯时间单位 */
#define UNIT_MS          100U
#define DOT_MS           (1U * UNIT_MS)   /* 点     100ms */
#define DASH_MS          (3U * UNIT_MS)   /* 划     300ms */
#define ELEM_GAP_MS      (1U * UNIT_MS)   /* 符号间隔 100ms */
#define CHAR_GAP_MS      (3U * UNIT_MS)   /* 字母间隔 300ms */
#define WORD_GAP_MS      (7U * UNIT_MS)   /* 单词间隔 700ms */

/**
  * @brief  响一声：精确 ms 毫秒，期间输出 2.5kHz 方波
  * @param  ms 响声时长（毫秒）
  */
static void Beep_once(uint32_t ms)
{
    uint32_t cycles = (ms * 1000U) / (2U * BEEP_HALF_PERIOD_US);  /* 完整方波周期数 */
    while (cycles--)
    {
        BEEP_ALL_ON();
        Delay_us(BEEP_HALF_PERIOD_US);   /* 200us 高 */
        BEEP_ALL_OFF();
        Delay_us(BEEP_HALF_PERIOD_US);   /* 200us 低 */
    }
}

/* 字母 S = 三短 ... */
static void Morse_S(void)
{
    Beep_once(DOT_MS);  Delay_ms(ELEM_GAP_MS);
    Beep_once(DOT_MS);  Delay_ms(ELEM_GAP_MS);
    Beep_once(DOT_MS);
}

/* 字母 O = 三长 --- */
static void Morse_O(void)
{
    Beep_once(DASH_MS); Delay_ms(ELEM_GAP_MS);
    Beep_once(DASH_MS); Delay_ms(ELEM_GAP_MS);
    Beep_once(DASH_MS);
}

int main(void)
{
    BEEP_GPIO_Config();              /* PA8 + PC0 推挽输出，默认静音 */

    while (1)
    {
        Morse_S();                   /* S: ... */
        Delay_ms(CHAR_GAP_MS);

        Morse_O();                   /* O: --- */
        Delay_ms(CHAR_GAP_MS);

        Morse_S();                   /* S: ... */
        Delay_ms(WORD_GAP_MS);       /* 一轮结束，停 700ms 再循环 */
    }
}
#endif /* DEMO_SOS */


/*======================================================================*
 * 示例 4：原 main.c
 *   蜂鸣器间断发声 —— 使用 TIM2 更新中断控制
 *
 *   原先的 SOS 程序靠软件延时产生节奏，现在改为硬件定时器中断：
 *     TIM2 每 1 ms 中断一次，在中断服务程序里切换蜂鸣器，
 *     实现 "响 500 ms -> 停 500 ms" 的间断效果。
 *     节奏可在 bsp_tim.h 中修改 BEEP_ON_MS / BEEP_OFF_MS。
 *     引脚：PA8(指南者) + PC0(霸道) 同时驱动。
 *======================================================================*/
#if (DEMO_SELECT == DEMO_BEEP_TIM)
int main(void)
{
    BEEP_GPIO_Config();          /* PA8 / PC0 推挽输出，默认静音 */

    BEEP_TIM_Interrupt_Config(); /* TIM2 1ms 中断，启动间断发声 */

    /* 发声节奏完全由 TIM2 中断控制，主循环无需做任何事 */
    while (1)
    {
    }
}
#endif /* DEMO_BEEP_TIM */


/*======================================================================*
 * 示例 5（本次新增）：复位常响常亮 + K1 灭 LED + K2 定时器间断响
 *
 *   野火「指南者」STM32F103 —— 使用定时器（TIM2）
 *
 *   1. 按下 RESET（NRST）复位后：
 *        - RGB 三个 LED 常亮；
 *        - 蜂鸣器【常响】（PA8 常开，不启动间断节拍）。
 *   2. 按下 K1（KEY1，PA0）：LED 全部熄灭（蜂鸣器不受影响，仍常响）。
 *   3. 按下 K2（KEY2，PC13）：启动 TIM2 1ms 更新中断，
 *        蜂鸣器改为【间断响】（响 BEEP_ON_MS / 停 BEEP_OFF_MS 循环，
 *        节奏在 bsp_tim.h 中修改，当前为 500ms/500ms）。
 *
 *   定时器说明：
 *       - 复位后常响阶段 TIM2 不参与，蜂鸣器由 GPIO 持续打开；
 *       - K2 按下后调用 BEEP_TIM_Interrupt_Config() 启动 TIM2，
 *         由 TIM2 中断服务程序（在 bsp_tim.c 中）产生间断节拍。
 *
 *   仅复用工程已有的 bsp_led / bsp_beep / bsp_key / bsp_tim 接口，
 *   未改动本文件夹中的任何其他文件。
 *======================================================================*/
#if (DEMO_SELECT == DEMO_KB_BEEP_TIM)
int main(void)
{
    uint8_t tim_started = 0u;   /* TIM2 是否已启动，避免 K2 连按时重复初始化 */

    /* 各模块自初始化 */
    LED_GPIO_Config();
    BEEP_GPIO_Config();
    KEY_GPIO_Config();

    /* 复位后初始状态：RGB 全亮 + 蜂鸣器常响 */
    LED_RGB(1, 1, 1);
    BEEP_ALL_ON();              /* 常响：PA8(指南者)/PC0(霸道) 持续输出 */

    while (1)
    {
        if (KEY1_PressEvent())       /* K1：只灭 LED */
        {
            LED_RGB(0, 0, 0);
        }

        if (KEY2_PressEvent())       /* K2：启动 TIM2，蜂鸣器改为间断响 */
        {
            if (tim_started == 0u)
            {
                BEEP_TIM_Interrupt_Config();  /* TIM2 1ms 中断 + 启动间断发声 */
                tim_started = 1u;
            }
            else
            {
                BEEP_TIM_BeepStart();         /* 已启动则恢复间断发声 */
            }
        }
    }
}
#endif /* DEMO_KB_BEEP_TIM */


/*======================================================================*
 * 示例 6：USART1 串口命令控制 红灯 / 蜂鸣器  —— task06-usart-control
 *
 *   硬件：野火指南者 STM32F103，USART1 = PA9(TX) / PA10(RX)
 *   参数：115200 - 8 - N - 1，APB2=72MHz，BRR=0x0271
 *
 *   功能（在野火多功能调试助手中发送单个字符）：
 *     发送 '1' -> 只有 RGB 红灯点亮（绿灯、蓝灯熄灭，蜂鸣器关闭）
 *     发送 '2' -> RGB 红灯熄灭（LED 全灭）
 *     发送 '3' -> 蜂鸣器响
 *     发送 '4' -> 蜂鸣器不响
 *     其它字符 -> 原样回显，不改变 LED / 蜂鸣器状态
 *
 *   实现：USART1 RXNE 接收中断中解析收到的字符并直接执行相应 GPIO 动作，
 *         同时把收到的字符回显到串口，便于在调试助手窗口中观察反馈。
 *
 *   注意：PA9/PA10 在 GPIOA->CRH 中的配置位 ——
 *         PA9 对应 bits[7:4]，PA10 对应 bits[8:11]。
 *         0x4B<<4 表示 PA9=0xB(复用推挽输出 TX)、PA10=0x4(浮空输入 RX)。
 *======================================================================*/
#if (DEMO_SELECT == DEMO_USART_ECHO)

/* 查询方式发送一个字符串（阻塞等待 TXE 置位） */
static void USART1_SendString(const char *str)
{
    while (*str)
    {
        while (!(USART1->SR & USART_SR_TXE)) { }
        USART1->DR = (uint16_t)(*str++);
    }
}

/* USART1 初始化：PA9=TX / PA10=RX, 115200-8N1, 使能 RXNE 中断 */
static void USART1_Init_115200(void)
{
    /* 1. 时钟：GPIOA + AFIO + USART1（均挂 APB2） */
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_AFIOEN | RCC_APB2ENR_USART1EN;

    /* 2. PA9(TX): 复用推挽输出 50MHz -> 0xB
          PA10(RX): 浮空输入          -> 0x4
          CRH 中 PA9(pin9) 占 bits[7:4]，PA10(pin10) 占 bits[11:8] */
    GPIOA->CRH &= ~((uint32_t)0xFF << 4);
    GPIOA->CRH |=  ((uint32_t)0x4B << 4);   /* PA9=0xB(TX), PA10=0x4(RX) */

    /* 3. 波特率：72MHz / 115200 = 39.0625 -> DIV mantissa=39(0x27) frac=1 -> 0x271 */
    USART1->BRR = (uint16_t)0x0271;

    /* 4. CR1: UE | TE | RE | RXNEIE */
    USART1->CR1 = (uint16_t)(USART_CR1_UE | USART_CR1_TE |
                             USART_CR1_RE | USART_CR1_RXNEIE);

    /* 5. NVIC：使能 USART1 中断 */
    {
        NVIC_InitTypeDef NVIC_InitStructure;
        NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
        NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
        NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
        NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
        NVIC_Init(&NVIC_InitStructure);
    }
}

int main(void)
{
    LED_GPIO_Config();
    BEEP_GPIO_Config();

    /* 上电初始状态：LED 全灭、蜂鸣器不响 */
    LED_RGB(0, 0, 0);
    BEEP_ALL_OFF();

    /* 串口初始化 + 上电只发一次的 banner */
    USART1_Init_115200();
    USART1_SendString("\r\n=== USART1 command control (115200 8-N-1) ===\r\n");
    USART1_SendString("Send '1': Red LED ON, BEEP OFF\r\n");
    USART1_SendString("Send '2': Red LED OFF\r\n");
    USART1_SendString("Send '3': Beeper ON\r\n");
    USART1_SendString("Send '4': Beeper OFF\r\n");

    /* 所有控制均在 USART1 接收中断中完成，主循环空转 */
    while (1)
    {
    }
}

/* USART1 接收中断：读 DR 清 RXNE，按字符控制红灯 / 蜂鸣器并回显 */
void USART1_IRQHandler(void)
{
    uint16_t ch;
    if (USART1->SR & USART_SR_RXNE)
    {
        ch = (uint16_t)(USART1->DR & (uint16_t)0x00FF);  /* 读 DR 自动清 RXNE */

        switch (ch)
        {
            case '1':
                LED_RGB(1, 0, 0);   /* 红灯亮，绿/蓝灭 */
                BEEP_ALL_OFF();     /* 关闭蜂鸣器：确保只有红灯亮 */
                break;
            case '2':
                LED_RGB(0, 0, 0);   /* 红灯灭（LED 全灭） */
                break;
            case '3':
                BEEP_ALL_ON();      /* 蜂鸣器响 */
                break;
            case '4':
                BEEP_ALL_OFF();     /* 蜂鸣器不响 */
                break;
            default:
                break;              /* 其它字符不改变状态 */
        }

        USART1->DR = ch;            /* 回显收到的字符 */
    }
}

#endif /* DEMO_USART_ECHO */


/*======================================================================*
 * 示例 7（新增）：DHT11 温湿度经 USART1 打印
 *
 *   来源：dht11_usart.c（原样添加，不改动其内容）
 *   硬件：DHT11 DATA -> PE6，VCC -> 3.3V/5V，GND 共地，DATA 与 VCC 间 4.7k 上拉
 *   串口：USART1 PA9(TX)/PA10(RX)，115200-8-N-1
 *   功能：上电等 2s 越过传感器初始化期，之后每 2s 读一次温湿度打印到串口
 *
 *   同一时刻仍只编译一个 main()：本示例用 DEMO_SELECT == DEMO_DHT11_USART
 *   与其它示例互斥，不会产生多重定义。要运行本示例，把 DEMO_SELECT 设为 7。
 *======================================================================*/
#if (DEMO_SELECT == DEMO_DHT11_USART)

/*==================== 1. 引脚配置（按实际接线修改） ====================*/
#define DHT11_GPIO_PORT    GPIOE
#define DHT11_GPIO_PIN     GPIO_Pin_6
#define DHT11_GPIO_CLK     RCC_APB2Periph_GPIOE

/*==================== 2. 私有 SysTick 延时 ====================*/
/* 用私有函数名，避免与 bsp_delay.c 的 Delay_ms/Delay_us 冲突 */

/** @brief 毫秒延时（SysTick 轮询，不占中断） */
static void dht_delay_ms(uint32_t ms)
{
    uint32_t reload = SystemCoreClock / 1000U - 1U;

    SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;
    SysTick->LOAD  = reload;
    SysTick->VAL   = 0U;
    SysTick->CTRL  = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;

    while (ms--)
    {
        while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0U) { }
    }

    SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;
}

/** @brief 微秒延时（SysTick 轮询） */
static void dht_delay_us(uint32_t us)
{
    uint32_t ticks = (SystemCoreClock / 1000000U) * us - 1U;

    SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;
    SysTick->LOAD  = ticks;
    SysTick->VAL   = 0U;
    SysTick->CTRL  = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;

    while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0U) { }

    SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;
}

/*==================== 3. DHT11 单总线驱动 ====================*/
#define DHT11_OK             0u
#define DHT11_ERR_TIMEOUT    1u
#define DHT11_ERR_CHECKSUM   2u

typedef struct {
    uint8_t humi_int;    /* 湿度整数 %RH */
    uint8_t humi_dec;    /* 湿度小数（DHT11 实际恒为 0） */
    uint8_t temp_int;    /* 温度整数 ℃（已去符号位） */
    uint8_t temp_dec;    /* 温度小数（DHT11 实际恒为 0） */
    uint8_t temp_neg;    /* 0=正温度，1=负温度 */
} DHT11_Data_TypeDef;

#define DHT11_DQ_HIGH()   GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN)
#define DHT11_DQ_LOW()    GPIO_ResetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN)
#define DHT11_DQ_READ()   GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN)

/* 数据线切换为输入（内部上拉，空闲保持高电平） */
static void dht_io_in(void)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin   = DHT11_GPIO_PIN;
    g.GPIO_Mode  = GPIO_Mode_IPU;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &g);
}

/* 数据线切换为推挽输出 */
static void dht_io_out(void)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin   = DHT11_GPIO_PIN;
    g.GPIO_Mode  = GPIO_Mode_Out_PP;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &g);
}

static void dht_gpio_config(void)
{
    RCC_APB2PeriphClockCmd(DHT11_GPIO_CLK, ENABLE);
    dht_io_in();
    DHT11_DQ_HIGH();
}

/** @brief 等待数据线变为 level，带超时；0=等到，1=超时 */
static uint8_t dht_wait_level(uint8_t level, uint16_t us)
{
    while (DHT11_DQ_READ() != level)
    {
        dht_delay_us(1);
        if (--us == 0u)
        {
            return 1u;
        }
    }
    return 0u;
}

/** @brief 读一个字节（高位先传） */
static uint8_t dht_read_byte(void)
{
    uint8_t i;
    uint8_t byte = 0u;

    for (i = 0u; i < 8u; i++)
    {
        dht_wait_level(0, 100);     /* 等本数据位低电平到来 */
        dht_wait_level(1, 100);     /* 等低电平结束（约 54us） */
        dht_delay_us(40);           /* 采样：0 的高仅 24us 已变低；1 的高 71us 仍为高 */
        byte <<= 1;
        if (DHT11_DQ_READ() != 0u)
        {
            byte |= 0x01u;
        }
    }
    return byte;
}

/** @brief 读一次温湿度；返回 DHT11_OK / ERR_TIMEOUT / ERR_CHECKSUM */
static uint8_t dht_read_data(DHT11_Data_TypeDef *data)
{
    uint8_t buf[5];
    uint8_t i;
    uint8_t sum;

    /* 主机起始信号：拉低 20ms，释放 13us，切回输入 */
    dht_io_out();
    DHT11_DQ_LOW();
    dht_delay_ms(20);
    DHT11_DQ_HIGH();
    dht_io_in();
    dht_delay_us(13);

    /* 等响应：低 83us + 高 87us */
    if (dht_wait_level(0, 100) != 0u) { return DHT11_ERR_TIMEOUT; }
    if (dht_wait_level(1, 200) != 0u) { return DHT11_ERR_TIMEOUT; }
    if (dht_wait_level(0, 200) != 0u) { return DHT11_ERR_TIMEOUT; }

    /* 读 5 字节（40 bit） */
    for (i = 0u; i < 5u; i++)
    {
        buf[i] = dht_read_byte();
    }

    /* 校验 */
    sum = (uint8_t)(buf[0] + buf[1] + buf[2] + buf[3]);
    if (sum != buf[4])
    {
        return DHT11_ERR_CHECKSUM;
    }

    /* 解析 */
    data->humi_int = buf[0];
    data->humi_dec = buf[1];
    data->temp_int = (uint8_t)(buf[2] & 0x7Fu);
    data->temp_dec = (uint8_t)(buf[3] & 0x0Fu);
    data->temp_neg = (uint8_t)((buf[3] & 0x80u) ? 1u : 0u);

    return DHT11_OK;
}

/*==================== 4. USART1 串口 ====================*/
static void usart1_init(void)
{
    /* PA9=TX(复用推挽 50MHz=0xB)，PA10=RX(浮空输入=0x4) */
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_AFIOEN | RCC_APB2ENR_USART1EN;
    GPIOA->CRH &= ~((uint32_t)0xFF << 4);
    GPIOA->CRH |=  ((uint32_t)0x4B << 4);

    USART1->BRR = (uint16_t)0x0271;   /* 72MHz / 115200 */
    USART1->CR1 = (uint16_t)(USART_CR1_UE | USART_CR1_TE | USART_CR1_RE);
}

static void usart1_send_char(uint16_t ch)
{
    while (!(USART1->SR & USART_SR_TXE)) { }
    USART1->DR = ch;
}

static void usart1_send_string(const char *str)
{
    while (*str)
    {
        usart1_send_char((uint16_t)*str++);
    }
}

static void usart1_send_number(uint16_t num)
{
    char buf[4];
    uint8_t i = 0u;

    if (num == 0u)
    {
        usart1_send_char('0');
        return;
    }
    while (num > 0u)
    {
        buf[i++] = (char)('0' + (num % 10u));
        num /= 10u;
    }
    while (i > 0u)
    {
        usart1_send_char((uint16_t)buf[--i]);
    }
}

static void dht11_print(const DHT11_Data_TypeDef *dht)
{
    usart1_send_string("Humidity: ");
    usart1_send_number(dht->humi_int);
    usart1_send_char('.');
    usart1_send_number(dht->humi_dec);
    usart1_send_string(" %RH, Temperature: ");
    if (dht->temp_neg)
    {
        usart1_send_char('-');
    }
    usart1_send_number(dht->temp_int);
    usart1_send_char('.');
    usart1_send_number(dht->temp_dec);
    usart1_send_string(" C\r\n");
}

/*==================== 5. 主程序（原样添加，未改动逻辑） ====================*/
int main(void)
{
    DHT11_Data_TypeDef dht;
    uint8_t ret;

    usart1_init();
    usart1_send_string("\r\n=== DHT11 Temperature & Humidity (USART1 115200) ===\r\n");
    usart1_send_string("Read every 2s. DHT11 DATA = PE6.\r\n");

    dht_gpio_config();
    dht_delay_ms(2000);              /* 上电等 2s 越过传感器初始化期 */

    while (1)
    {
        /* 连续读 2 次：第一次触发采集，取第二次为当前值 */
        ret = dht_read_data(&dht);
        dht_delay_ms(2000);
        ret = dht_read_data(&dht);

        if (ret == DHT11_OK)
        {
            dht11_print(&dht);
        }
        else if (ret == DHT11_ERR_CHECKSUM)
        {
            usart1_send_string("DHT11 checksum error, data discarded.\r\n");
        }
        else
        {
            usart1_send_string("DHT11 no response, check wiring.\r\n");
        }
        /* 上面已延时 2s，满足两次通信间隔 >= 2s 的要求 */
    }
}

#endif /* DEMO_DHT11_USART */


/*======================================================================*
 * 示例 8（本次新增）：FreeRTOS 五任务并发
 *   按键控制 / 串口控制 / LED 七色循环 / 蜂鸣器响应 / DHT11 温湿度
 *
 *   五个功能作为五个独立任务并发运行，由 FreeRTOS v9.0.0 调度：
 *     - 原 main.c 示例 1~7 一行未删，仍可用 DEMO_SELECT 切换回去；
 *     - 内核源码在工程根目录 FreeRTOS/；
 *     - 任务实现在 User/app_freertos.c；
 *     - 中断向量 SysTick/SVC/PendSV 由 FreeRTOS 端口接管
 *       （stm32f10x_it.c 中三个空函数已用 #if 0 屏蔽）。
 *
 *   要运行本示例：保持默认 DEMO_SELECT == DEMO_FREERTOS（即 8）。
 *   接线：DHT11 DATA=PE6；USART1 PA9(TX)/PA10(RX)=115200。
 *         K1=PA0, K2=PC13；RGB LED: PB5/PB0/PB1；蜂鸣器 PA8/PC0。
 *======================================================================*/
#if (DEMO_SELECT == DEMO_FREERTOS)
#include "app_freertos.h"

int main(void)
{
    App_FreeRTOS_Init();     /* 初始化外设 + 创建五个任务 + 启动调度器 */
    for (;;) { }             /* 正常不会执行到这里 */
}
#endif /* DEMO_FREERTOS */
