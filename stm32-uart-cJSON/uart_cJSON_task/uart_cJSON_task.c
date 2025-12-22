#include "uart_cJSON_task.h"
#include "cJSON.h"
#include "stm32g4xx_hal_uart.h"
#include "usart.h"
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "FreeRTOS.h"
#include "cmsis_os.h"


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
    uint8_t parse_buffer[UART_CJSON_TASK_RX_BUFFER_SIZE];  // 解析专用缓冲区
    uint32_t rx_buffer_index;
    uint32_t rx_buffer_size;
    uint32_t rx_timeout;
    uint32_t rx_timer_counter;  // 接收超时计数器（单位：ms）
    volatile uint8_t data_ready;  // 数据就绪标志
    volatile uint8_t is_parsing;  // 解析进行中标志

};

static struct uart_cJSON_task_t uart_cJSON_task;
static uint8_t send_data_busy;
static void parse_json_test(cJSON *json);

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
    // 初始化缓冲区
    memset(uart_cJSON_task.rx_buffer, 0, UART_CJSON_TASK_RX_BUFFER_SIZE);
    memset(uart_cJSON_task.rx_dma_buffer, 0, UART_CJSON_TASK_RX_DMA_BUFFER_SIZE);
    memset(uart_cJSON_task.parse_buffer, 0, UART_CJSON_TASK_RX_BUFFER_SIZE);
    uart_cJSON_task.rx_buffer_index = 0;
    uart_cJSON_task.rx_buffer_size = 0;
    uart_cJSON_task.rx_timeout = 0;
    uart_cJSON_task.rx_timer_counter = 0;
    uart_cJSON_task.data_ready = 0;
    uart_cJSON_task.is_parsing = 0;

    // 使能串口IDLE中断
    __HAL_UART_ENABLE_IT(uart_cJSON_task.huart, UART_IT_IDLE);
    // 初始化DMA
    HAL_UART_Receive_DMA(uart_cJSON_task.huart, uart_cJSON_task.rx_dma_buffer, UART_CJSON_TASK_RX_DMA_BUFFER_SIZE);
    send_data_busy = 0;
}

/**
 * @brief 任务循环
 * @param 无
 * @return 无
 * @note 在任务循环中调用
 */
void uart_cJSON_task_loop(void)
{
    // 检查数据就绪标志
    if (uart_cJSON_task.data_ready == 1)
    {
        // 设置解析标志
        uart_cJSON_task.is_parsing = 1;
        
        // 将rx_buffer复制到parse_buffer进行解析，保护原始数据
        memcpy(uart_cJSON_task.parse_buffer, uart_cJSON_task.rx_buffer, uart_cJSON_task.rx_buffer_size);
        
        // 确保解析缓冲区以null结尾，用于cJSON解析
        if (uart_cJSON_task.rx_buffer_size < UART_CJSON_TASK_RX_BUFFER_SIZE)
        {
            uart_cJSON_task.parse_buffer[uart_cJSON_task.rx_buffer_size] = '\0';
        }
        else
        {
            uart_cJSON_task.parse_buffer[UART_CJSON_TASK_RX_BUFFER_SIZE - 1] = '\0';
        }
        
        // 解析JSON数据
        cJSON *json = cJSON_Parse((const char *)uart_cJSON_task.parse_buffer);
        
        if (json != NULL)
        {
            // JSON解析成功，处理数据
            parse_json_test(json);
            
            // 释放cJSON对象
            cJSON_Delete(json);
            
            // 解析成功，清除接收缓冲区
            uart_cJSON_task.rx_buffer_index = 0;
            uart_cJSON_task.rx_buffer_size = 0;
            memset(uart_cJSON_task.parse_buffer, 0, UART_CJSON_TASK_RX_BUFFER_SIZE);
            
            // 停止定时器，重置计数器
            uart_cJSON_task.rx_timer_counter = 0;
            
            // 清除数据就绪标志
            uart_cJSON_task.data_ready = 0;
        }
        else
        {
            // JSON解析失败，保留数据继续等待新数据
            // 不清除rx_buffer，等待更多数据片段到达
            // 清除数据就绪标志，等待下次数据到达
            uart_cJSON_task.data_ready = 0;
        }
        
        // 清除解析标志
        uart_cJSON_task.is_parsing = 0;
    }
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

    // 检查缓冲区溢出
    if(uart_cJSON_task.rx_buffer_index + UART_CJSON_TASK_RX_DMA_BUFFER_SIZE >= UART_CJSON_TASK_RX_BUFFER_SIZE)
    {
        // 缓冲区溢出，重置缓冲区
        uart_cJSON_task.rx_buffer_index = 0;
        uart_cJSON_task.rx_buffer_size = 0;
        // 清空缓冲区，防止脏数据
        memset(uart_cJSON_task.rx_buffer, 0, UART_CJSON_TASK_RX_BUFFER_SIZE);
        // 重置定时器计数器
        uart_cJSON_task.rx_timer_counter = 0;
    }
    else
    {
        // 将数据从DMA缓冲区拷贝到接收缓冲区
        memcpy(uart_cJSON_task.rx_buffer+uart_cJSON_task.rx_buffer_index, uart_cJSON_task.rx_dma_buffer, UART_CJSON_TASK_RX_DMA_BUFFER_SIZE);
        // 更新接收缓冲区索引
        uart_cJSON_task.rx_buffer_index += UART_CJSON_TASK_RX_DMA_BUFFER_SIZE;
        // 更新接收缓冲区大小
        uart_cJSON_task.rx_buffer_size = uart_cJSON_task.rx_buffer_index;
        // 重置定时器计数器（接收到新数据）
        uart_cJSON_task.rx_timer_counter = 0;
        // 设置数据就绪标志
        uart_cJSON_task.data_ready = 1;
        // 重新启动DMA接收
        HAL_UART_Receive_DMA(uart_cJSON_task.huart, uart_cJSON_task.rx_dma_buffer, UART_CJSON_TASK_RX_DMA_BUFFER_SIZE);
    }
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

    // send_data_busy = 0;
}

/**
 * @brief 在串口空闲中断中调用
 * @param 无
 * @return 无
 * @note 在串口空闲中断中调用
 */
void uart_cJSON_task_idle_callback(void)
{
    // 清除串口空闲中断标志
    __HAL_UART_CLEAR_IDLEFLAG(uart_cJSON_task.huart);
    
    // 停止DMA接收
    HAL_UART_DMAStop(uart_cJSON_task.huart);
    
    // 计算本次接收到的数据长度
    uint32_t received_length = UART_CJSON_TASK_RX_DMA_BUFFER_SIZE - __HAL_DMA_GET_COUNTER(uart_cJSON_task.huart->hdmarx);
    
    // 检查接收长度有效性
    if (received_length > 0 && received_length <= UART_CJSON_TASK_RX_DMA_BUFFER_SIZE)
    {
        // 检查缓冲区溢出
        if (uart_cJSON_task.rx_buffer_index + received_length >= UART_CJSON_TASK_RX_BUFFER_SIZE)
        {
            // 缓冲区溢出，重置缓冲区
            uart_cJSON_task.rx_buffer_index = 0;
            uart_cJSON_task.rx_buffer_size = 0;
            // 清空缓冲区，防止脏数据
            memset(uart_cJSON_task.rx_buffer, 0, UART_CJSON_TASK_RX_BUFFER_SIZE);
            // 重置定时器计数器
            uart_cJSON_task.rx_timer_counter = 0;
        }
        else
        {
            // 将数据从DMA缓冲区拷贝到接收缓冲区
            memcpy(&uart_cJSON_task.rx_buffer[uart_cJSON_task.rx_buffer_index], 
                   uart_cJSON_task.rx_dma_buffer, 
                   received_length);
            
            uart_cJSON_task.rx_buffer_index += received_length;
            
            // 更新接收缓冲区大小
            uart_cJSON_task.rx_buffer_size = uart_cJSON_task.rx_buffer_index;
            
            // 重置定时器计数器（接收到新数据）
            uart_cJSON_task.rx_timer_counter = 0;
            
            // 设置数据就绪标志
            uart_cJSON_task.data_ready = 1;
        }
    }
    
    // 重新启动DMA接收
    HAL_UART_Receive_DMA(uart_cJSON_task.huart, uart_cJSON_task.rx_dma_buffer, UART_CJSON_TASK_RX_DMA_BUFFER_SIZE);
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
    
    // 检查是否有数据积累且未解析成功
    if (uart_cJSON_task.rx_buffer_index > 0)
    {
        // 计数器自增
        uart_cJSON_task.rx_timer_counter++;
        
        // 检查是否超时（100ms）
        if (uart_cJSON_task.rx_timer_counter >= 100)
        {
            // 超时，清除脏数据
            // 停止DMA接收
            HAL_UART_DMAStop(uart_cJSON_task.huart);
            
            // 清除接收缓冲区
            uart_cJSON_task.rx_buffer_index = 0;
            uart_cJSON_task.rx_buffer_size = 0;
            memset(uart_cJSON_task.rx_buffer, 0, UART_CJSON_TASK_RX_BUFFER_SIZE);
            
            // 清空DMA接收缓存
            memset(uart_cJSON_task.rx_dma_buffer, 0, UART_CJSON_TASK_RX_DMA_BUFFER_SIZE);
            
            // 重新启动DMA接收
            HAL_UART_Receive_DMA(uart_cJSON_task.huart, uart_cJSON_task.rx_dma_buffer, UART_CJSON_TASK_RX_DMA_BUFFER_SIZE);
            
            // 重置计数器
            uart_cJSON_task.rx_timer_counter = 0;
            
            // 清除数据就绪标志
            uart_cJSON_task.data_ready = 0;
        }
    }
}

static void uart_cJSON_task_send_data(const char *data, uint32_t data_size)
{
    if (uart_cJSON_task.huart != NULL)
    {
        HAL_UART_Transmit(uart_cJSON_task.huart, (uint8_t *)data, data_size, 1000);
    }
}

static void parse_json_test(cJSON *json)
{
    // 解析JSON数据
    cJSON *msg = cJSON_GetObjectItem(json, "msg");
    if (msg != NULL && cJSON_IsNumber(msg))
    {
        char msg_str[100];
        snprintf(msg_str, sizeof(msg_str), "msg: %d\r\n", msg->valueint);
        uart_cJSON_task_send_data(msg_str, strlen(msg_str));
    }
    else if (msg != NULL && cJSON_IsString(msg))
    {
        char msg_str[100];
        memset(msg_str, 0, sizeof(msg_str));
        strcpy(msg_str, msg->valuestring);
        strcat(msg_str, "\r\n");
        uart_cJSON_task_send_data(msg_str, strlen(msg_str));
    }
}

