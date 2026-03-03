#include "utils.h"

String Utils::formatSensorReading(int val) {
    if(val < 0) return "----";
    if (val > 10000) return "10K+"; 
    
    if (val >= 1000) {
        float kVal = val / 1000.0;
        // If it's a perfect 1K, 2K, etc., don't show .0
        if (val % 1000 == 0) {
            return String((int)kVal) + "K";
        }
        // Otherwise show one decimal (e.g., 2.5K)
        return String(kVal, 1) + "K";
    }
    
    // Standard 3-digit padding for values < 1000
    char buffer[5];
    snprintf(buffer, sizeof(buffer), "%03d", val);
    return String(buffer);
}