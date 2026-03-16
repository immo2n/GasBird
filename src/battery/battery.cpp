#include "battery.h"
#include "../config.h"
#include "../pins.h"

float Battery::percentage(int adcReading)
{
    float adcVoltage = (adcReading / MAX_ADC_VALUE_12BIT) * SOC_VOLTAGE_REF;
    float batteryVoltage = adcVoltage * ADC_DIVIDE_RATIO * ADC_CALIBRATION_VALUE;

    if (batteryVoltage <= 3.0)
        return 0;
    if (batteryVoltage >= 4.2)
        return 100;

    return ((batteryVoltage - 3.0) / (4.2 - 3.0)) * 100.0;
}