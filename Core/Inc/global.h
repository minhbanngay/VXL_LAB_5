#ifndef GLOBAL_H
#define GLOBAL_H

#include "main.h"
#include <stdint.h>

#define MAX_BUFFER_SIZE 30

#define CMD_NONE 0
#define CMD_RST  1
#define CMD_OK   2

extern ADC_HandleTypeDef hadc1;
extern UART_HandleTypeDef huart2;

extern uint8_t temp;
extern volatile uint8_t buffer[MAX_BUFFER_SIZE];
extern volatile uint8_t index_buffer;
extern volatile uint8_t index_read;
extern volatile uint8_t buffer_flag;
extern volatile uint8_t buffer_overflow;

extern uint8_t command_flag;
extern uint8_t command_data;
extern uint32_t ADC_value;
extern uint8_t send_count;

#endif
