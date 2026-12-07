#ifndef TIMER_H
#define TIMER_H

#include "config.h"

// Timer2 configuration
#define TIMER2_PRESCALER     16UL
#define TIMER2_POSTSCALER    1UL
#define TIMER_TICK_HZ        1000UL

// Calculate Timer2 period register
#define TIMER2_PR_VALUE \
    ((_XTAL_FREQ / \
    (4UL * TIMER2_PRESCALER * \
    TIMER2_POSTSCALER * TIMER_TICK_HZ)) - 1UL)

// Initialization
void TIMER_Init(void);

// Get elapsed milliseconds
uint32_t TIMER_GetMillis(void);

// Get elapsed whole seconds
uint32_t TIMER_GetSeconds(void);

// Check whether an interval has elapsed
bool TIMER_HasElapsed(uint32_t startTime,
                      uint32_t intervalMs);

#endif
