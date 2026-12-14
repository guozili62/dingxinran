# 按键控制模块（野火指南者 STM32F103VET6）

改成了按键开关式控制：**按一下开始，再按一下停止**。上电后不动作，等第一次按键。

## 行为

| 按键 | 引脚 | 按一下 | 再按一下 |
| --- | --- | --- | --- |
| K1 | PA0 | 七色 RGB 循环开始，500 ms 换一色 | 停止，立即熄灭 |
| K2 | PC13 | 报警音开始，循环播放 | 停止，立即静音 |

两个按键互不影响：蜂鸣器正在响 2 秒长音时按 K1 依然立刻响应，反过来也一样。

## 文件

| 文件 | 说明 |
| --- | --- |
| `main.c` | 最小入口：只做 `APP_KEY_Init()` + `while(1) APP_KEY_Task()`，不做任何自动运行 |
| `app_key.h` | 接口：`APP_KEY_Init()` / `APP_KEY_Task()` |
| `app_key.c` | 按键扫描 + 两个输出的开关状态机（原 `app_ctrl.c` 的内容） |
| `bsp_led.h/.c` | PB5/PB0/PB1 共阳 RGB，低电平点亮，七色表 |
| `beeper.h/.c` | PA8 经 S8550 PNP 驱动，低电平响 |

## 相比原来那版改了什么

1. **按键从"按住等松手"改成 20 ms 采样状态机**。原来在 `while (KEY1_DOWN)` 里死等松手，按住期间整个程序停住；现在按下沿触发、松手才解锁，长按不会连发，也不会卡住主循环。
2. **修掉 SysTick 被关掉的隐患**。原来的 `LED_Delay_ms()` 结尾 `SysTick->CTRL = 0`，如果工程里还有基于 SysTick 的 `delay_ms()`，之后再调用会永久卡死（表现为"按一下能用，再按就没反应"）。现在延时前保存、结束后原样写回 `LOAD/VAL/CTRL`。
3. **蜂鸣器改为循环播放直到再按一次**。原来 3 遍结束自己停，第二次按键变成"重新开始"，与"按一下停止"不符。想恢复旧行为，把 `app_key.c` 里 `BEEP_REPEAT_FOREVER` 改成 `0`。
4. **停止是立即的**：K1 停止立刻三通道全灭，K2 停止立刻拉高 PA8 静音，状态变量一并清零。

## 加到 Keil 工程

1. 把 `app_key.c`、`bsp_led.c`、`beeper.c` 加入工程（`main.c` 用你自己的也行，只需把自动运行的代码换成下面两行）。
2. 头文件目录里放好 4 个 `.h`。
3. `main()` 里：

```c
#include "app_key.h"

int main(void)
{
    APP_KEY_Init();
    while (1) {
        APP_KEY_Task();
    }
}
```

4. 如果工程里已经有自己的 `bsp_led.c` / `beeper.c` / `delay.c`，保留你原来的也能跑，只要函数名对得上：`LED_GPIO_Config`、`LED_SetColor`、`LED_NextColor`、`LED_Delay_ms`、`BEEP_Init`、`BEEP_On`、`BEEP_Off`。这种情况下建议至少把两处延时改成"用完还原 SysTick"，否则可能和第 2 点同样的坑。

## 可调参数（都在文件顶部）

| 参数 | 位置 | 含义 |
| --- | --- | --- |
| `COLOR_HOLD_MS` | `app_key.c` | 每色停留时间，默认 500 ms |
| `LOOP_TICK_MS` | `app_key.c` | 任务节拍，默认 20 ms |
| `KEY_DEBOUNCE_TICKS` | `app_key.c` | 消抖拍数，2 拍 = 40 ms |
| `BEEP_REPEAT_FOREVER` | `app_key.c` | 1 = 循环响，0 = 响 3 遍自停 |
| `SHORT_MS` / `LONG_MS` / `GAP_MS` | `beeper.c` | 短鸣、长鸣、间隔时长 |

## 备注

- 按键电路是"另一端接 3V3"，所以按下读**高**，代码用 `GPIO_Mode_IPD` 下拉。若你的板子按下读低，把 `KEY1_DOWN` / `KEY2_DOWN` 宏改成 `== 0` 并把模式改成 `GPIO_Mode_IPU`。
- 延时用轮询 `SysTick`，不产生中断，工程里有没有 `SysTick_Handler` 都不冲突。
- 全部文件为纯 ASCII，Keil 里打开不会乱码。
