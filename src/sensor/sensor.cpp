#include "sensor.h"
#include <Arduino.h>
#include "../pins.h"

#define CALIBRATION_SAMPLES 50
#define CALIBRATION_INTERVAL 100

float GasSensor::Ro = 10.0;
int GasSensor::calibrationSamples = 0;
float GasSensor::rsSum = 0;
unsigned long GasSensor::lastSampleTime = 0;
bool GasSensor::calibrated = false;

void GasSensor::begin()
{
    calibrationSamples = 0;
    rsSum = 0;
    calibrated = false;
}

void GasSensor::update()
{
    if (calibrated)
        return;

    unsigned long now = millis();

    if (now - lastSampleTime >= CALIBRATION_INTERVAL)
    {
        lastSampleTime = now;

        float adc = readRaw();
        rsSum += adc;
        calibrationSamples++;

        if (calibrationSamples >= CALIBRATION_SAMPLES)
        {
            Ro = rsSum / calibrationSamples;  // baseline in clean air
            calibrated = true;
        }
    }
}

bool GasSensor::isCalibrated()
{
    return calibrated;
}

float GasSensor::readRaw()
{
    const int samples = 8;  // smooth ADC noise
    long sum = 0;
    for (int i = 0; i < samples; i++)
    {
        sum += analogRead(MQ6_PIN);
        delay(2);  // short delay to reduce noise
    }
    return (float)(sum / samples);  // **raw ADC value**
}