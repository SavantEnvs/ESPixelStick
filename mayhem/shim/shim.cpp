// Definitions for the Arduino/ESP8266 host shim and the firmware globals main.cpp would provide.
#include "ESPixelStick.h"
#include <LittleFS.h>
#include <SdFat.h>
#include <ESP8266WiFi.h>

HardwareSerial Serial;
EspClass ESP;
UpdaterClass Update;
fs::FS LittleFS;
SdFs *g_sdShimFs;
SPIClass SPI;
WiFiClass WiFi;
const String emptyString;

static unsigned long g_ms = 0;
unsigned long millis() { return g_ms += 1; }
unsigned long micros() { return g_ms * 1000; }
void delay(unsigned long ms) { g_ms += ms; }
void yield() {}

bool Print::enabled() const { static int e = getenv("MAYHEM_SHIM_LOG") ? 1 : 0; return e; }
size_t Print::printf(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt);
    int n = 0;
    if (enabled()) n = vfprintf(stderr, fmt, ap);
    va_end(ap);
    return n < 0 ? 0 : (size_t)n;
}

// Flash/partition size the shim pretends to have (ESP8266 4 MB board, 2 MB sketch / 1 MB FS).
static const size_t kSketchSpace = 0x200000, kFsSpace = 0x100000;
bool UpdaterClass::begin(size_t sz, int cmd) {
    begins++;
    if (inProgress) { error = UPDATE_ERROR_SIZE; return false; }  // core refuses a second begin
    size_t limit = (cmd == U_FS) ? kFsSpace : kSketchSpace;
    if (sz == 0 || sz > limit) { error = UPDATE_ERROR_SPACE; return false; }
    size = sz; written = 0; command = cmd; error = UPDATE_ERROR_OK; inProgress = true;
    return true;
}
size_t UpdaterClass::write(uint8_t *data, size_t len) {
    if (!inProgress) { error = UPDATE_ERROR_WRITE; return 0; }
    if (written + len > size) { error = UPDATE_ERROR_SPACE; return 0; }
    // Touch every byte the firmware hands us, as the flash write would, so ASan sees over-reads.
    for (size_t i = 0; i < len; i++) { hash ^= data[i]; hash *= 16777619u; }
    written += len; totalWritten += len;
    if (progress) progress(written, size);
    return len;
}
bool UpdaterClass::end(bool evenIfRemaining) {
    ends++;
    if (!inProgress) return false;
    inProgress = false;
    if (!evenIfRemaining && written != size) { error = UPDATE_ERROR_SIZE; return false; }
    return true;
}
void UpdaterClass::reset() {
    size = written = totalWritten = 0; command = -1; begins = ends = 0;
    error = UPDATE_ERROR_OK; hash = 2166136261u; inProgress = false; progress = nullptr;
}

// main.cpp helpers referenced by logcon()/EFUpdate.
void _logcon(String &DriverName, String Message) {
    if (Serial.enabled()) fprintf(stderr, "[%s] %s\n", DriverName.c_str(), Message.c_str());
}
void FeedWDT() {}

// Other main.cpp globals and helpers the firmware sources reference.
bool IsBooting = false;
bool ConsoleUartIsActive = false;
uint32_t DiscardedRxData = 0;
bool ResetWiFi = false;
bool ConfigSaveNeeded = false;
config_t config;
static bool g_rebootRequested;
void RequestReboot(String &, uint32_t, bool) { g_rebootRequested = true; }
bool RebootInProgress() { return g_rebootRequested; }
void DelayReboot(uint32_t) {}
void PrettyPrint(JsonObject &, String) {}
void PrettyPrint(JsonArray &, String) {}
void PrettyPrint(JsonDocument &, String) {}

ConstConfig_t ConstConfig = {"configFoundHere", "4.x-dev", "host-shim", "/config.json", 1};
