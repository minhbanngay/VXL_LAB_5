#include "command_parser.h"
#include "global.h"

#define PARSER_WAIT_START 0
#define PARSER_COMMAND    1
#define PARSER_RST_S      2
#define PARSER_RST_T      3
#define PARSER_RST_END    4
#define PARSER_OK_K       5
#define PARSER_OK_END     6

static uint8_t parser_status = PARSER_WAIT_START;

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

    /* A new start character also recovers an incomplete/invalid command. */
    if (data == '!')
    {
        parser_status = PARSER_COMMAND;
        return;
    }

    switch (parser_status)
    {
        case PARSER_WAIT_START:
            break;

        case PARSER_COMMAND:
            parser_status = PARSER_WAIT_START;
            if (data == 'R') parser_status = PARSER_RST_S;
            if (data == 'O') parser_status = PARSER_OK_K;
            break;

        case PARSER_RST_S:
            parser_status = PARSER_WAIT_START;
            if (data == 'S') parser_status = PARSER_RST_T;
            break;

        case PARSER_RST_T:
            parser_status = PARSER_WAIT_START;
            if (data == 'T') parser_status = PARSER_RST_END;
            break;

        case PARSER_RST_END:
            parser_status = PARSER_WAIT_START;
            if (data == '#')
            {
                command_data = CMD_RST;
                command_flag = 1;
            }
            break;

        case PARSER_OK_K:
            parser_status = PARSER_WAIT_START;
            if (data == 'K') parser_status = PARSER_OK_END;
            break;

        case PARSER_OK_END:
            parser_status = PARSER_WAIT_START;
            if (data == '#')
            {
                command_data = CMD_OK;
                command_flag = 1;
            }
            break;

        default:
            parser_status = PARSER_WAIT_START;
            break;
    }
}
