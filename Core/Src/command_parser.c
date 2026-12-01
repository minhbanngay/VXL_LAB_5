#include "command_parser.h"
#include "global.h"
#include <string.h>

#define PARSER_WAIT_START 0
#define PARSER_READ_COMMAND 1

static uint8_t parser_status = PARSER_WAIT_START;
static char command[4];
static uint8_t command_length = 0;

void command_parser_fsm(void)
{
    /* Take one byte and update the shared flag without racing the RX ISR. */
    uint32_t mask = __get_PRIMASK();
    __disable_irq();

    if (buffer_overflow == 1)
    {
        index_read = index_buffer;
        buffer_overflow = 0;
        buffer_flag = 0;
        parser_status = PARSER_WAIT_START;
        command_length = 0;
        __set_PRIMASK(mask);
        return;
    }

    if (index_read == index_buffer)
    {
        buffer_flag = 0;
        __set_PRIMASK(mask);
        return;
    }

    uint8_t data = buffer[index_read];
    index_read++;
    if (index_read >= MAX_BUFFER_SIZE) index_read = 0;
    buffer_flag = (index_read != index_buffer);
    __set_PRIMASK(mask);

    switch (parser_status)
    {
        case PARSER_WAIT_START:
            if (data == '!')
            {
                command_length = 0;
                parser_status = PARSER_READ_COMMAND;
            }
            break;

        case PARSER_READ_COMMAND:
            if (data == '!')
            {
                command_length = 0;
                break;
            }

            if (data == '#')
            {
                command[command_length] = '\0';

                if (command_length == 3 && strcmp(command, "RST") == 0)
                {
                    command_data = CMD_RST;
                    command_flag = 1;
                }

                if (command_length == 2 && strcmp(command, "OK") == 0)
                {
                    command_data = CMD_OK;
                    command_flag = 1;
                }

                parser_status = PARSER_WAIT_START;
                break;
            }

            /* RST is the longest command: 3 letters plus the string terminator. */
            if (command_length >= sizeof(command) - 1)
            {
                parser_status = PARSER_WAIT_START;
                break;
            }

            command[command_length++] = (char)data;
            break;

        default:
            parser_status = PARSER_WAIT_START;
            break;
    }
}
