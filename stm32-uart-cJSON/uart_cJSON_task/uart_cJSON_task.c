#include "uart_cJSON_task.h"
#include "cJSON.h"
#include "usart.h"

// 接收缓冲区大小
#define UART_CJSON_TASK_RX_BUFFER_SIZE 1024
// 接收超时时间
#define UART_CJSON_TASK_RX_TIMEOUT 200 // 200ms
// 接收dma缓冲区大小
#define UART_CJSON_TASK_RX_DMA_BUFFER_SIZE 32


// 任务结构体
struct uart_cJSON_task_t
{
    UART_HandleTypeDef *huart;
    uint8_t rx_dma_buffer[UART_CJSON_TASK_RX_DMA_BUFFER_SIZE];
    uint8_t rx_buffer[UART_CJSON_TASK_RX_BUFFER_SIZE];
    uint32_t rx_buffer_index;
    uint32_t rx_buffer_size;
    uint32_t rx_timeout;

};

static struct uart_cJSON_task_t uart_cJSON_task;


/**
 * @brief 初始化UART和cJSON任务
 * @param huart UART句柄
 * @return 无
 * @note 在任务循环前调用
 */
void uart_cJSON_task_init(UART_HandleTypeDef *huart)
{
    // 初始化UART
    uart_cJSON_task.huart = huart;
    // 初始化cJSON
    uart_cJSON_task.rx_buffer_index = 0;
    uart_cJSON_task.rx_buffer_size = 0;
    uart_cJSON_task.rx_timeout = 0;

    // 使能串口IDLE中断
    __HAL_UART_ENABLE_IT(uart_cJSON_task.huart, UART_IT_IDLE);
    // 初始化DMA
    HAL_UART_Receive_DMA(uart_cJSON_task.huart, uart_cJSON_task.rx_dma_buffer, UART_CJSON_TASK_RX_DMA_BUFFER_SIZE);
}

/**
 * @brief 任务循环
 * @param 无
 * @return 无
 * @note 在任务循环中调用
 */
void uart_cJSON_task_loop(void)
{
    // 任务循环
}


/**
 * @brief DMA接收中断中调用
 * @param 无
 * @return 无
 * @note 在DMA接收中断中调用
 */
void uart_cJSON_task_dma_receive_callback(void)
{
    // DMA接收中断中调用
    HAL_UART_Receive_DMA(uart_cJSON_task.huart, uart_cJSON_task.rx_dma_buffer, UART_CJSON_TASK_RX_DMA_BUFFER_SIZE);
}

/**
 * @brief DMA发送中断中调用
 * @param 无
 * @return 无
 * @note 在DMA发送中断中调用
 */
void uart_cJSON_task_dma_send_callback(void)
{
    // DMA发送中断中调用
}

/**
 * @brief 在串口空闲中断中调用
 * @param 无
 * @return 无
 * @note 在串口空闲中断中调用
 */
void uart_cJSON_task_idle_callback(void)
{
    // 在串口空闲中断中调用
}

/**
 * @brief 1ms定时器中断中调用
 * @param 无
 * @return 无
 * @note 在1ms定时器中断中调用
 */
void uart_cJSON_task_1ms_timer_callback(void)
{
    // 1ms定时器中断中调用
}
