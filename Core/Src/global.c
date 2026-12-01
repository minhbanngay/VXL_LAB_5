#include "global.h"

uint8_t temp = 0;
volatile uint8_t buffer[MAX_BUFFER_SIZE] = {0};
volatile uint8_t index_buffer = 0;
volatile uint8_t index_read = 0;
volatile uint8_t buffer_flag = 0;
volatile uint8_t buffer_overflow = 0;

uint8_t command_flag = 0;
uint8_t command_data = CMD_NONE;
uint32_t ADC_value = 0;
uint8_t send_count = 0;
