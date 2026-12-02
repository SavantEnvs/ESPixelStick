#pragma once
#include <Arduino.h>
struct WiFiEventStationModeGotIP { IPAddress ip, mask, gw; };
struct WiFiEventStationModeDisconnected { String ssid; uint8_t reason = 0; };
struct WiFiEventHandlerOpaque {};
typedef std::shared_ptr<WiFiEventHandlerOpaque> WiFiEventHandler;
class WiFiClass {
public:
    String macAddress() { return String("02:00:00:00:00:01"); }
    IPAddress localIP() { return IPAddress(192, 168, 1, 50); }
    IPAddress softAPIP() { return IPAddress(192, 168, 4, 1); }
    bool isConnected() { return false; }
    int status() { return 0; }
    String SSID() { return String("shim"); }
    int32_t RSSI() { return -50; }
    String hostname() { return String("espixelstick"); }
};
extern WiFiClass WiFi;
