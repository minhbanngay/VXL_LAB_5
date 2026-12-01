#include "uart_communication.h"
#include "global.h"
#include "software_timer.h"
#include <stdio.h>

#define UART_WAIT_REQUEST 0
#define UART_SEND_DATA    1
#define UART_WAIT_ACK     2

static uint8_t uart_status = UART_WAIT_REQUEST;
static char str[20];
static uint16_t length = 0;

void uart_communication_fsm(void)
{
    uint8_t command = CMD_NONE;
    if (command_flag == 1)
    {
        command = command_data;
        command_flag = 0;
    }

    switch (uart_status)
    {
        case UART_WAIT_REQUEST:
            if (command != CMD_RST) break;

            send_count = 0;
            setTimer(0);

            if (HAL_ADC_PollForConversion(&hadc1, 10) != HAL_OK)
            {
                HAL_UART_Transmit(&huart2, (uint8_t *)"ADC timeout\r\n", 13, 1000);
                break;
            }

            ADC_value = HAL_ADC_GetValue(&hadc1);
            length = (uint16_t)sprintf(str, "!ADC=%lu#\r\n", (unsigned long)ADC_value);
            uart_status = UART_SEND_DATA;
            break;

        case UART_SEND_DATA:
            /* Accept an ACK that arrives just before a pending retry. */
            if (command == CMD_OK)
            {
                setTimer(0);
                uart_status = UART_WAIT_REQUEST;
                break;
            }

            if (HAL_UART_Transmit(&huart2, (uint8_t *)str, length, 1000) != HAL_OK)
                break;

            send_count++;
            if (send_count >= 3)
            {
                setTimer(0);
                uart_status = UART_WAIT_REQUEST;
                break;
            }

            setTimer(3000);
            uart_status = UART_WAIT_ACK;
            break;

        case UART_WAIT_ACK:
            if (command == CMD_OK)
            {
                setTimer(0);
                uart_status = UART_WAIT_REQUEST;
                break;
            }

            if (timer_flag == 1)
            {
                timer_flag = 0;
                uart_status = UART_SEND_DATA;
            }
            break;

        default:
            uart_status = UART_WAIT_REQUEST;
            break;
    }
}
