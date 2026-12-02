// Host shim of the Arduino / ESP8266 core surface ESPixelStick's firmware headers use.
// Only what the fuzzed translation units need; behaviour mirrors the ESP8266 core where it matters.
#pragma once
#ifndef ARDUINO
#define ARDUINO 10819
#endif
#ifndef ESP8266
#define ESP8266 1
#endif
// ArduinoJson (real, v7.3.0) sees ARDUINO and would pull in Stream/Print/PROGMEM support; the
// firmware code under test only needs its Arduino String integration.
#define ARDUINOJSON_ENABLE_PROGMEM 1
#define ARDUINOJSON_ENABLE_ARDUINO_STREAM 0
#define ARDUINOJSON_ENABLE_ARDUINO_PRINT 0
#define ARDUINOJSON_ENABLE_ARDUINO_STRING 1
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <math.h>
#include <arpa/inet.h>
#include <string>
#include <functional>
#include <memory>
#include <algorithm>

typedef unsigned int uint;
typedef bool boolean;
typedef uint8_t byte;

#define PROGMEM
#define PGM_P const char *
#define F(s) ((const __FlashStringHelper *)(s))
#define FPSTR(p) ((const __FlashStringHelper *)(p))
#define F_CPU 80000000L
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define HEX 16
#define DEC 10
#define pgm_read_byte(p) (*(const uint8_t *)(p))
#define pgm_read_ptr(p) (*(void * const *)(p))
#define strcpy_P strcpy
#define strlen_P strlen
#define memcpy_P memcpy

class __FlashStringHelper {};
#define strncmp_P strncmp
#define strcmp_P strcmp

#include <type_traits>
// The firmware mixes 32-bit and size_t operands in min()/max(); size_t is 32-bit on the ESP8266,
// so the core's single-type min/max accepts them there. Mixed-type versions keep that working here.
template <class A, class B> inline typename std::common_type<A, B>::type min(A a, B b) { return b < a ? b : a; }
template <class A, class B> inline typename std::common_type<A, B>::type max(A a, B b) { return a < b ? b : a; }

class String {
public:
    String() {}
    String(const char *s) { if (s) s_ = s; }
    String(const char *s, size_t n) { if (s) s_.assign(s, n); }
    String(const __FlashStringHelper *s) { if (s) s_ = (const char *)s; }
    String(const std::string &s) : s_(s) {}
    String(const String &o) = default;
    String(String &&o) = default;
    explicit String(char c) { s_.assign(1, c); }
    String(int v, unsigned char base = 10) { num((long long)v, base); }
    String(unsigned int v, unsigned char base = 10) { unum(v, base); }
    String(long v, unsigned char base = 10) { num(v, base); }
    String(unsigned long v, unsigned char base = 10) { unum(v, base); }
    String(long long v, unsigned char base = 10) { num(v, base); }
    String(unsigned long long v, unsigned char base = 10) { unum(v, base); }
    String(unsigned char v, unsigned char base = 10) { unum(v, base); }
    String(float v, unsigned char dec = 2) { fl(v, dec); }
    String(double v, unsigned char dec = 2) { fl(v, dec); }
    String &operator=(const String &o) = default;
    String &operator=(String &&o) = default;
    String &operator=(const char *s) { s_ = s ? s : ""; return *this; }
    String &operator=(const __FlashStringHelper *s) { s_ = s ? (const char *)s : ""; return *this; }

    const char *c_str() const { return s_.c_str(); }
    unsigned int length() const { return (unsigned int)s_.size(); }
    void clear() { s_.clear(); }
    bool isEmpty() const { return s_.empty(); }
    bool reserve(unsigned int n) { s_.reserve(n); return true; }
    bool concat(const String &o) { s_ += o.s_; return true; }
    bool concat(const char *s) { if (s) s_ += s; return true; }
    bool concat(const char *s, unsigned int n) { if (s) s_.append(s, n); return true; }
    bool concat(char c) { s_ += c; return true; }
    template <typename T> String &operator+=(const T &v) { s_ += String(v).s_; return *this; }
    String &operator+=(const String &o) { s_ += o.s_; return *this; }
    String &operator+=(const char *s) { if (s) s_ += s; return *this; }
    String &operator+=(char c) { s_ += c; return *this; }
    char operator[](unsigned int i) const { return i < s_.size() ? s_[i] : 0; }
    char &operator[](unsigned int i) { static char dummy; if (i >= s_.size()) { dummy = 0; return dummy; } return s_[i]; }
    char charAt(unsigned int i) const { return (*this)[i]; }
    bool equals(const String &o) const { return s_ == o.s_; }
    bool equals(const char *o) const { return s_ == (o ? o : ""); }
    bool equalsIgnoreCase(const String &o) const { return strcasecmp(c_str(), o.c_str()) == 0; }
    bool operator==(const String &o) const { return s_ == o.s_; }
    bool operator==(const char *o) const { return equals(o); }
    bool operator!=(const String &o) const { return s_ != o.s_; }
    bool operator!=(const char *o) const { return !equals(o); }
    bool operator<(const String &o) const { return s_ < o.s_; }
    int compareTo(const String &o) const { return strcmp(c_str(), o.c_str()); }
    bool startsWith(const String &p) const { return s_.compare(0, p.s_.size(), p.s_) == 0; }
    bool endsWith(const String &p) const { return s_.size() >= p.s_.size() && s_.compare(s_.size() - p.s_.size(), p.s_.size(), p.s_) == 0; }
    int indexOf(char c, unsigned int from = 0) const { auto p = s_.find(c, from); return p == std::string::npos ? -1 : (int)p; }
    int indexOf(const String &t, unsigned int from = 0) const { auto p = s_.find(t.s_, from); return p == std::string::npos ? -1 : (int)p; }
    int lastIndexOf(char c) const { auto p = s_.rfind(c); return p == std::string::npos ? -1 : (int)p; }
    int lastIndexOf(const String &t) const { auto p = s_.rfind(t.s_); return p == std::string::npos ? -1 : (int)p; }
    String substring(unsigned int b) const { return b >= s_.size() ? String() : String(s_.substr(b)); }
    String substring(unsigned int b, unsigned int e) const { if (b > e) std::swap(b, e); if (b >= s_.size()) return String(); return String(s_.substr(b, std::min<size_t>(e, s_.size()) - b)); }
    void replace(const String &f, const String &r) { if (f.s_.empty()) return; size_t p = 0; while ((p = s_.find(f.s_, p)) != std::string::npos) { s_.replace(p, f.s_.size(), r.s_); p += r.s_.size(); } }
    void remove(unsigned int i) { if (i < s_.size()) s_.erase(i); }
    void remove(unsigned int i, unsigned int n) { if (i < s_.size()) s_.erase(i, n); }
    void toLowerCase() { for (auto &c : s_) c = (char)tolower((unsigned char)c); }
    void toUpperCase() { for (auto &c : s_) c = (char)toupper((unsigned char)c); }
    void trim() { size_t b = s_.find_first_not_of(" \t\r\n"); if (b == std::string::npos) { s_.clear(); return; } size_t e = s_.find_last_not_of(" \t\r\n"); s_ = s_.substr(b, e - b + 1); }
    long toInt() const { return strtol(c_str(), nullptr, 10); }
    float toFloat() const { return strtof(c_str(), nullptr); }
    void toCharArray(char *buf, unsigned int n, unsigned int idx = 0) const { getBytes((unsigned char *)buf, n, idx); }
    void getBytes(unsigned char *buf, unsigned int n, unsigned int idx = 0) const { if (!n || !buf) return; if (idx >= s_.size()) { buf[0] = 0; return; } size_t c = std::min<size_t>(n - 1, s_.size() - idx); memcpy(buf, s_.data() + idx, c); buf[c] = 0; }
    explicit operator bool() const { return true; }
    const std::string &std() const { return s_; }

private:
    std::string s_;
    void num(long long v, int base) { if (base == 10) s_ = std::to_string(v); else unum((unsigned long long)v, base); }
    void unum(unsigned long long v, int base) { char b[72]; int i = 70; b[71] = 0; if (!v) b[i--] = '0'; while (v) { int d = v % base; b[i--] = d < 10 ? '0' + d : 'A' + d - 10; v /= base; } s_ = &b[i + 1]; }
    void fl(double v, int dec) { char b[64]; snprintf(b, sizeof b, "%.*f", dec, v); s_ = b; }
};
inline String operator+(const String &a, const String &b) { String r(a); r.concat(b); return r; }
inline String operator+(const String &a, const char *b) { String r(a); r.concat(b); return r; }
inline String operator+(const char *a, const String &b) { String r(a); r.concat(b); return r; }
inline String operator+(const String &a, const __FlashStringHelper *b) { String r(a); r.concat((const char *)b); return r; }
inline String operator+(const String &a, char b) { String r(a); r.concat(b); return r; }
template <typename T> inline String operator+(const String &a, T b) { String r(a); r.concat(String(b)); return r; }

extern const String emptyString;
inline String int64String(int64_t v, uint8_t base = 10, bool prefix = false, bool sign = false) { (void)prefix; (void)sign; return String((long long)v, base); }
inline String int64String(uint64_t v, uint8_t base = 10, bool prefix = false) { (void)prefix; return String((unsigned long long)v, base); }

// Console: quiet by default so the fuzzer is not slowed by logging; MAYHEM_SHIM_LOG=1 prints.
class Print {
public:
    bool enabled() const;
    template <typename T> size_t print(const T &v) { String s(v); if (enabled()) fputs(s.c_str(), stderr); return s.length(); }
    size_t print(const char *v) { if (enabled() && v) fputs(v, stderr); return v ? strlen(v) : 0; }
    template <typename T> size_t println(const T &v) { size_t n = print(v); print("\n"); return n + 1; }
    size_t println() { return print("\n"); }
    size_t printf(const char *fmt, ...) __attribute__((format(printf, 2, 3)));
    size_t write(uint8_t c) { if (enabled()) fputc(c, stderr); return 1; }
    size_t write(const uint8_t *b, size_t n) { if (enabled()) fwrite(b, 1, n, stderr); return n; }
    void flush() {}
    void begin(unsigned long) {}
    int available() { return 0; }
    int read() { return -1; }
};
class HardwareSerial : public Print {};
extern HardwareSerial Serial;

unsigned long millis();
unsigned long micros();
void delay(unsigned long ms);
void yield();
inline void pinMode(int, int) {}
inline void digitalWrite(int, int) {}
inline int digitalRead(int) { return 0; }

#define IRAM_ATTR
#define ICACHE_RAM_ATTR
#define MISO 12
#define MOSI 13
#define SCK 14
#define SS 15

class IPAddress {
public:
    IPAddress() {}
    IPAddress(uint8_t a, uint8_t b, uint8_t c, uint8_t d) { v_ = (uint32_t)a | (uint32_t)b << 8 | (uint32_t)c << 16 | (uint32_t)d << 24; }
    IPAddress(uint32_t v) : v_(v) {}
    operator uint32_t() const { return v_; }
    uint8_t operator[](int i) const { return (v_ >> (8 * i)) & 0xff; }
    uint8_t &operator[](int i) { return ((uint8_t *)&v_)[i & 3]; }
    bool operator==(const IPAddress &o) const { return v_ == o.v_; }
    bool operator!=(const IPAddress &o) const { return v_ != o.v_; }
    bool fromString(const char *s) { unsigned a, b, c, d; if (sscanf(s, "%u.%u.%u.%u", &a, &b, &c, &d) != 4 || a > 255 || b > 255 || c > 255 || d > 255) return false; *this = IPAddress(a, b, c, d); return true; }
    bool fromString(const String &s) { return fromString(s.c_str()); }
    String toString() const { char b[16]; snprintf(b, sizeof b, "%u.%u.%u.%u", (*this)[0], (*this)[1], (*this)[2], (*this)[3]); return String(b); }
    bool isSet() const { return v_ != 0; }
private:
    uint32_t v_ = 0;
};
#undef INADDR_NONE
#define INADDR_NONE IPAddress(0u)
#define IPADDR_BROADCAST ((uint32_t)0xffffffffUL)
#include <sys/time.h>

class SPISettings { public: SPISettings(uint32_t, uint8_t, uint8_t) {} SPISettings() {} };
#define MSBFIRST 1
#define SPI_MODE0 0
class SPIClass {
public:
    void begin(...) {} void end() {} void setFrequency(uint32_t) {}
    void beginTransaction(SPISettings) {} void endTransaction() {} uint8_t transfer(uint8_t) { return 0; }
};
extern SPIClass SPI;

class EspClass {
public:
    void wdtDisable() {}
    void wdtEnable(uint32_t = 0) {}
    uint32_t getChipId() { return 0x123456; }
    uint32_t getCycleCount() { return 0; }
    uint32_t getFreeSketchSpace() { return 0x200000; }
    uint32_t getFreeHeap() { return 40000; }
    void restart() {}
    void wdtFeed() {}
};
extern EspClass ESP;

// ESP8266 core Updater surface (Updater.h). The shim keeps what was written so harnesses and the
// self-test can check it: Update.written bytes and a running FNV-1a hash of their content.
#define UPDATE_ERROR_OK (0)
#define UPDATE_ERROR_WRITE (1)
#define UPDATE_ERROR_ERASE (2)
#define UPDATE_ERROR_READ (3)
#define UPDATE_ERROR_SPACE (4)
#define UPDATE_ERROR_SIZE (5)
#define UPDATE_ERROR_STREAM (6)
#define UPDATE_ERROR_MD5 (7)
#define UPDATE_ERROR_FLASH_CONFIG (8)
#define UPDATE_ERROR_NEW_FLASH_CONFIG (9)
#define UPDATE_ERROR_MAGIC_BYTE (10)
#define UPDATE_ERROR_BOOTSTRAP (11)
#define UPDATE_ERROR_SIGN (12)
#define U_FLASH 0
#define U_FS 100
#define U_AUTH 200
class UpdaterClass {
public:
    typedef std::function<void(size_t, size_t)> THandlerFunction_Progress;
    bool begin(size_t size, int command = U_FLASH);
    size_t write(uint8_t *data, size_t len);
    bool end(bool evenIfRemaining = false);
    uint8_t getError() { return error; }
    void runAsync(bool) {}
    UpdaterClass &onProgress(THandlerFunction_Progress fn) { progress = fn; return *this; }
    void reset();
    // shim bookkeeping
    size_t size = 0, written = 0, totalWritten = 0;
    int command = -1, begins = 0, ends = 0;
    uint8_t error = UPDATE_ERROR_OK;
    uint32_t hash = 2166136261u;
    bool inProgress = false;
    THandlerFunction_Progress progress;
};
extern UpdaterClass Update;
