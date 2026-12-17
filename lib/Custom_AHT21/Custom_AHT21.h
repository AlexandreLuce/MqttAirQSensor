#ifndef Custom_AHT21
#define Custom_AHT21

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_AHTX0.h>

/**
 * @brief struct for data incoming from AHT21 sensor
 *
 * It serves as schema for storing intro friendly variables the attributes
 * received by the AHT21 sensor reading
 */
struct AHT21Data
{
    bool ok;        // false when the sensor could not be read
    float temp;     // degC
    float humidity; // %RH
};

class CustomAHT21
{
public:
    // Returns false when the sensor does not answer (does not block).
    bool begin(TwoWire *wire = &Wire);
    AHT21Data read();

private:
    Adafruit_AHTX0 aht;
};

#endif
