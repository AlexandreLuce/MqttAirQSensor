#include "Custom_AHT21.h"

bool CustomAHT21::begin(TwoWire *wire)
{
    return aht.begin(wire);
}

AHT21Data CustomAHT21::read()
{
    AHT21Data data = {false, NAN, NAN};
    sensors_event_t humidity, temp;

    if (aht.getEvent(&humidity, &temp))
    {
        data.ok = true;
        data.temp = temp.temperature;
        data.humidity = humidity.relative_humidity;
    }

    return data;
}
