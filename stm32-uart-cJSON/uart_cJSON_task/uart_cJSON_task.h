#ifndef UART_CJSON_TASK_H
#define UART_CJSON_TASK_H

#include "main.h"

/**
 * @brief 初始化UART和cJSON任务
 * @param 无
 * @return 无
 * @note 在任务循环前调用
 */
void uart_cJSON_task_init(UART_HandleTypeDef *huart);

/**
 * @brief 任务循环
 * @param 无
 * @return 无
 * @note 在任务循环中调用
 */
void uart_cJSON_task_loop(void);

/**
 * @brief DMA接收中断中调用
 * @param 无
 * @return 无
 * @note 在DMA接收中断中调用
 */
void uart_cJSON_task_dma_receive_callback(void);

/**
 * @brief DMA发送中断中调用
 * @param 无
 * @return 无
 * @note 在DMA发送中断中调用
 */
void uart_cJSON_task_dma_send_callback(void);

/**
 * @brief 在串口空闲中断中调用
 * @param 无
 * @return 无
 * @note 在串口空闲中断中调用
 */
void uart_cJSON_task_idle_callback(void);

/**
 * @brief 1ms定时器中断中调用
 * @param 无
 * @return 无
 * @note 在1ms定时器中断中调用
 */
void uart_cJSON_task_1ms_timer_callback(void);

#endif
