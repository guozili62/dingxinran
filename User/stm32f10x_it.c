/**
  ******************************************************************************
  * @file    中断服务函数源文件
  * @brief   本文件存放 Cortex-M3 内核异常与外设中断的服务函数。
  *          源自 ST 标准外设库 V3.5.0 模板，注释已全部中文化。
  * @note    FreeRTOS 接管了 SVC、PendSV、SysTick 三个异常，
  *          对应的空函数已用 #if 0 屏蔽，详见各函数上方说明。
  ******************************************************************************
  */

/* 头文件包含 ----------------------------------------------------------------*/
#include "stm32f10x_it.h"

extern void TimingDelay_Decrement(void);

/** @addtogroup STM32F10x_StdPeriph_Template
  * @{
  */

/* 私有类型定义 --------------------------------------------------------------*/
/* 私有宏定义 ----------------------------------------------------------------*/
/* 私有宏 --------------------------------------------------------------------*/
/* 私有变量 ------------------------------------------------------------------*/
/* 私有函数声明 --------------------------------------------------------------*/
/* 私有函数实现 --------------------------------------------------------------*/

/******************************************************************************/
/*                     Cortex-M3 内核异常处理函数                              */
/******************************************************************************/

/**
  * @brief  不可屏蔽中断（NMI）异常处理函数。
  * @param  无
  * @retval 无
  */
void NMI_Handler(void)
{
}

/**
  * @brief  硬件错误（Hard Fault）异常处理函数。
  * @param  无
  * @retval 无
  */
void HardFault_Handler(void)
{
  /* 发生硬件错误时进入死循环，便于调试器定位 */
  while (1)
  {
  }
}

/**
  * @brief  存储器管理错误（Memory Manage）异常处理函数。
  * @param  无
  * @retval 无
  */
void MemManage_Handler(void)
{
  /* 发生存储器管理错误时进入死循环 */
  while (1)
  {
  }
}

/**
  * @brief  总线错误（Bus Fault）异常处理函数。
  * @param  无
  * @retval 无
  */
void BusFault_Handler(void)
{
  /* 发生总线错误时进入死循环 */
  while (1)
  {
  }
}

/**
  * @brief  用法错误（Usage Fault）异常处理函数。
  * @param  无
  * @retval 无
  */
void UsageFault_Handler(void)
{
  /* 发生用法错误时进入死循环 */
  while (1)
  {
  }
}

#if 0   /* FreeRTOS 端口接管：FreeRTOSConfig.h 已将 vPortSVCHandler 重定向为 SVC_Handler */
/**
  * @brief  SVCall 异常处理函数。
  * @param  无
  * @retval 无
  */
void SVC_Handler(void)
{
}
#endif

/**
  * @brief  调试监视（Debug Monitor）异常处理函数。
  * @param  无
  * @retval 无
  */
void DebugMon_Handler(void)
{
}

#if 0   /* FreeRTOS 端口接管：FreeRTOSConfig.h 已将 xPortPendSVHandler 重定向为 PendSV_Handler */
/**
  * @brief  PendSVC 异常处理函数。
  * @param  无
  * @retval 无
  */
void PendSV_Handler(void)
{
}
#endif

#if 0   /* FreeRTOS 端口接管：FreeRTOSConfig.h 已将 xPortSysTickHandler 重定向为 SysTick_Handler */
/**
  * @brief  SysTick 系统节拍异常处理函数。
  * @param  无
  * @retval 无
  */
void SysTick_Handler(void)
{

}
#endif


/******************************************************************************/
/*                      STM32F10x 外设中断服务函数                            */
/*  如需使用某个外设中断，请在此处添加对应的中断服务函数；可用的中断函数名    */
/*  请参考启动文件（startup_stm32f10x_xx.s）。                                */
/******************************************************************************/

/**
  * @brief  外设中断（PPP）请求服务函数示例。
  * @param  无
  * @retval 无
  */
/*void PPP_IRQHandler(void)
{
}*/

/**
  * @}
  */

/******************************** 文件结束 *********************************/
