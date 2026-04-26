//
// Created by Taseny on 24-11-11.
//

#include "irq.h"
#include "main.h"
uint16_t ms_ticks = 0;




void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim == &htim9)
    {
        if (++ms_ticks == 5001) ms_ticks = 1;
    }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart == &huart1)
    {

        if (rx_buffer_index < UART_BUFFER_SIZE - 1)
        {
            if (rx_buffer[rx_buffer_index - 1] == '!' && rx_buffer[rx_buffer_index] == '#')
            {
                /*字符串处理 帧尾\r\n*/
                CMD_structure.recieved_complete_flag = 1;
                memcpy(CMD_structure.uart_rx_data_packet, rx_buffer, sizeof(rx_buffer));
                CMD_structure.frame_packet_size = rx_buffer_index + 1;
                rx_buffer_index = 0;
                memset(rx_buffer, 0, sizeof(rx_buffer));    //Clear the rx_buffer
            }
            else
            {
                rx_buffer_index++;
            }
        }
        else
        {
            printf("\r\nERROR:Get the Max UART rx buffer!\r\n");
            rx_buffer_index = 0;
            memset(rx_buffer, 0, sizeof(rx_buffer));
        }
    }
    HAL_UART_Receive_IT(&huart1, &rx_buffer[rx_buffer_index], 1);
}