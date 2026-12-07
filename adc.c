#include "adc.h"

// =====================================
// ADC initialization
// =====================================

void ADC_Init(void)
{
    // Disable ADC during configuration
    ADCON0bits.ADON = 0;

    // Clear ADC control registers
    ADCON0 = 0x00;
    ADCON1 = 0x00;
    ADCON2 = 0x00;

    // Select initial ADC channel
    ADCON0bits.CHS = ADC_CHANNEL_PH;

    // Voltage references: VDD and VSS
    ADCON1bits.PVCFG = 0b00;
    ADCON1bits.NVCFG = 0b00;

    // Right-justified ADC result
    ADCON2bits.ADFM = 1;

    // Acquisition time: 8 TAD
    ADCON2bits.ACQT = 0b100;

    // ADC conversion clock: FOSC / 16
    ADCON2bits.ADCS = 0b101;

    // Disable ADC interrupt
    PIE1bits.ADIE = 0;

    // Clear ADC interrupt flag
    PIR1bits.ADIF = 0;

    // Enable ADC peripheral
    ADCON0bits.ADON = 1;
}


// =====================================
// Read a single ADC sample
// =====================================

uint16_t ADC_Read(uint8_t channel)
{
    // Select analog input channel
    ADCON0bits.CHS = channel;

    // Clear previous conversion flag
    PIR1bits.ADIF = 0;

    // Start acquisition and conversion
    ADCON0bits.GO = 1;

    // Wait until conversion completes
    while (ADCON0bits.GO)
    {
    }

    // Combine high and low result bytes
    return ((uint16_t)ADRESH << 8) | ADRESL;
}


// =====================================
// Read averaged ADC samples
// =====================================

uint16_t ADC_ReadAverage(uint8_t channel,
                         uint8_t samples)
{
    uint32_t sum = 0;
    uint8_t i;

    // Prevent division by zero
    if (samples == 0)
    {
        return 0;
    }

    for (i = 0; i < samples; i++)
    {
        sum += ADC_Read(channel);
    }

    return (uint16_t)(sum / samples);
}


// =====================================
// Convert ADC result to voltage
// =====================================

float ADC_ToVoltage(uint16_t adcValue)
{
    return ((float)adcValue *
            ADC_REF_VOLTAGE) / ADC_MAX_VALUE;
}

