#pragma once
#include <Arduino.h>
class EspalexaDevice;
typedef std::function<void(EspalexaDevice *)> DeviceCallbackFunction;
class EspalexaDevice {
public:
    uint8_t getValue() { return 0; }
    uint8_t getPercent() { return 0; }
    uint32_t getRGB() { return 0; }
    String getName() { return String(); }
};
