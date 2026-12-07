
#include "timer.h"

// Validate calculated Timer2 period
#if TIMER2_PR_VALUE > 255UL
#error "Timer2 period exceeds PR2 register range"
#endif

#if (_XTAL_FREQ % \
    (4UL * TIMER2_PRESCALER * \
    TIMER2_POSTSCALER * TIMER_TICK_HZ)) != 0UL
#error "Timer2 configuration does not produce exact tick frequency"
#endif

// Private millisecond counter
static volatile uint32_t systemMilliseconds = 0UL;


// =====================================
// Initialize Timer2
// =====================================

void TIMER_Init(void)
{
    // Disable global interrupts
    INTCONbits.GIE = 0;

    // Disable interrupt priority levels
    RCONbits.IPEN = 0;

    // Stop Timer2
    T2CONbits.TMR2ON = 0;

    // Clear Timer2 control register
    T2CON = 0x00;

    // Reset millisecond counter
    systemMilliseconds = 0UL;

    // Select prescaler 1:16
    T2CONbits.T2CKPS = 0b10;

    // Select postscaler 1:1
    T2CONbits.T2OUTPS = 0b0000;

    // Set timer period
    PR2 = (uint8_t)TIMER2_PR_VALUE;

    // Reset timer counter
    TMR2 = 0;

    // Clear Timer2 interrupt flag
    PIR1bits.TMR2IF = 0;

    // Enable Timer2 interrupt
    PIE1bits.TMR2IE = 1;

    // Enable peripheral interrupts
    INTCONbits.PEIE = 1;

    // Start Timer2
    T2CONbits.TMR2ON = 1;

    // Enable global interrupts
    INTCONbits.GIE = 1;
}


// =====================================
// Interrupt Service Routine
// =====================================

void __interrupt() ISR(void)
{
    // Check Timer2 interrupt
    if (PIE1bits.TMR2IE &&
        PIR1bits.TMR2IF)
    {
        // Clear interrupt flag
        PIR1bits.TMR2IF = 0;

        // Increment millisecond counter
        systemMilliseconds++;
    }
}


// =====================================
// Get elapsed milliseconds
// =====================================

uint32_t TIMER_GetMillis(void)
{
    uint32_t milliseconds;
    uint8_t interruptState;

    // Save current interrupt state
    interruptState = INTCONbits.GIE;

    // Temporarily disable interrupts
    INTCONbits.GIE = 0;

    // Safely copy 32-bit counter
    milliseconds = systemMilliseconds;

    // Restore previous interrupt state
    INTCONbits.GIE = interruptState;

    return milliseconds;
}


// =====================================
// Get elapsed whole seconds
// =====================================

uint32_t TIMER_GetSeconds(void)
{
    return TIMER_GetMillis() / 1000UL;
}


// =====================================
// Check elapsed time interval
// =====================================

bool TIMER_HasElapsed(uint32_t startTime,
                      uint32_t intervalMs)
{
    uint32_t currentTime;

    currentTime = TIMER_GetMillis();

    return ((uint32_t)
            (currentTime - startTime)
            >= intervalMs);
}
