#ifndef GAS_SENSOR_H
#define GAS_SENSOR_H

class GasSensor
{
public:
    static void begin();
    static void update();         // for calibration
    static float readRaw();       // returns smoothed ADC value
    static bool isCalibrated();

private:
    static float Ro;             // sensor baseline in clean air
    static int calibrationSamples;
    static float rsSum;
    static unsigned long lastSampleTime;
    static bool calibrated;
};

#endif