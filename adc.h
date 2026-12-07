#ifndef ADC_H
#define ADC_H

#include "config.h"

// ADC channel definitions
#define ADC_CHANNEL_PH 0U
#define ADC_CHANNEL_SOIL 1U

// ADC initialization
void ADC_Init(void);

// Read raw ADC value
uint16_t ADC_Read(uint8_t channel);

// Read avaeraged ADC value
uint16_t ADC_ReadAverage(uint8_t channel, uint8_t samples);

// Convert ADC result to voltage 
float ADC_ToVoltage(uint16_t adcValue);

#endif

