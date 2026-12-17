/**
  ******************************************************************************
  * @file    标准外设库配置文件
  * @brief   集中包含各外设头文件，并配置参数检查宏。
  *          源自 ST 标准外设库 V3.5.0 模板，注释已全部中文化。
  ******************************************************************************
  */

/* 防止头文件被重复包含 ------------------------------------------------------*/
#ifndef __STM32F10x_CONF_H
#define __STM32F10x_CONF_H

/* 头文件包含 ----------------------------------------------------------------*/
/* 注释或取消注释下面某一行，即可禁用或启用对应外设头文件的包含 */
#include "stm32f10x_adc.h"
#include "stm32f10x_bkp.h"
#include "stm32f10x_can.h"
#include "stm32f10x_cec.h"
#include "stm32f10x_crc.h"
#include "stm32f10x_dac.h"
#include "stm32f10x_dbgmcu.h"
#include "stm32f10x_dma.h"
#include "stm32f10x_exti.h"
#include "stm32f10x_flash.h"
#include "stm32f10x_fsmc.h"
#include "stm32f10x_gpio.h"
#include "stm32f10x_i2c.h"
#include "stm32f10x_iwdg.h"
#include "stm32f10x_pwr.h"
#include "stm32f10x_rcc.h"
#include "stm32f10x_rtc.h"
#include "stm32f10x_sdio.h"
#include "stm32f10x_spi.h"
#include "stm32f10x_tim.h"
#include "stm32f10x_usart.h"
#include "stm32f10x_wwdg.h"
#include "misc.h" /* NVIC 与 SysTick 的高层函数（对 CMSIS 函数的补充） */

/* 导出类型 ------------------------------------------------------------------*/
/* 导出常量 ------------------------------------------------------------------*/
/* 取消下面一行的注释，即可在标准外设库驱动代码中展开 assert_param 参数检查宏 */
/* #define USE_FULL_ASSERT    1 */

/* 导出宏 --------------------------------------------------------------------*/
#ifdef  USE_FULL_ASSERT

/**
  * @brief  assert_param 宏用于检查函数参数是否合法。
  * @param  expr：若表达式为假，则调用 assert_failed 函数，
  *         报告调用处的源文件名与行号；若为真，则不产生任何操作。
  * @retval 无
  */
  #define assert_param(expr) ((expr) ? (void)0 : assert_failed((uint8_t *)__FILE__, __LINE__))
/* 导出函数 ------------------------------------------------------------------*/
  void assert_failed(uint8_t* file, uint32_t line);
#else
  #define assert_param(expr) ((void)0)
#endif /* 结束：USE_FULL_ASSERT */

#endif /* 结束：__STM32F10x_CONF_H */

/******************************** 文件结束 *********************************/
