#ifndef SOFTWARE_TIMER_H
#define SOFTWARE_TIMER_H

extern volatile int timer_flag;

/* duration is in milliseconds; SysTick calls timerRun() every 1 ms. */
void setTimer(int duration);
void timerRun(void);

#endif
