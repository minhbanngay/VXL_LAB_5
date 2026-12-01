#include "software_timer.h"
#include "main.h"

static volatile int timer_counter = 0;
volatile int timer_flag = 0;

void setTimer(int duration)
{
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    timer_counter = duration;
    timer_flag = 0;
    __set_PRIMASK(mask);
}

void timerRun(void)
{
    if (timer_counter > 0)
    {
        timer_counter--;
        if (timer_counter == 0) timer_flag = 1;
    }
}
