// Host shim of me-no-dev/ESPAsyncUDP: the harness builds AsyncUDPPacket over an exact-size buffer.
#pragma once
#include <Arduino.h>
#include <functional>
#include <vector>
class AsyncUDPPacket {
public:
    AsyncUDPPacket(uint8_t *d, size_t n) : d_(d), n_(n) {}
    uint8_t *data() { return d_; }
    size_t length() { return n_; }
    bool isBroadcast() { return false; }
    bool isMulticast() { return false; }
    IPAddress remoteIP() { return IPAddress(192, 168, 1, 10); }
    uint16_t remotePort() { return 32320; }
    IPAddress localIP() { return IPAddress(192, 168, 1, 50); }
    uint16_t localPort() { return 32320; }
    size_t write(const uint8_t *, size_t n) { return n; }
private:
    uint8_t *d_; size_t n_;
};
// Reply buffer (ESP8266 AsyncUDPMessage): collects what the firmware writes so a test can read it back.
class AsyncUDPMessage {
public:
    explicit AsyncUDPMessage(size_t = 1460) {}
    size_t write(const uint8_t *d, size_t n) { buf.insert(buf.end(), d, d + n); return n; }
    size_t write(uint8_t c) { buf.push_back(c); return 1; }
    uint8_t *data() { return buf.data(); }
    size_t length() { return buf.size(); }
    std::vector<uint8_t> buf;
};
typedef std::function<void(AsyncUDPPacket &)> AuPacketHandlerFunction;
// InputDDP placement-news its AsyncUDP into a plain `char _udp[sizeof(AsyncUDP)]` member, which has no
// alignment guarantee. The real ESP8266 class only needs 4-byte alignment; a std::function member would
// need 8 on the host and make UBSan flag every call. So this socket has no data members (alignment 1)
// and keeps its state in statics: the last socket that registered a handler, and that handler, so a
// harness can deliver a datagram through the handler the firmware installed itself (listen + onPacket).
class AsyncUDP {
public:
    static inline AsyncUDP *lastListener = nullptr;
    static inline AuPacketHandlerFunction lastHandler;
    // The last datagram sent with sendTo (a reply), kept for the known-answer tests.
    static inline std::vector<uint8_t> lastSent;
    bool listen(uint16_t) { return true; }
    bool listen(IPAddress, uint16_t) { return true; }
    bool listenMulticast(IPAddress, uint16_t, uint8_t = 1) { return true; }
    void onPacket(AuPacketHandlerFunction f) { lastHandler = f; lastListener = this; }
    size_t sendTo(AsyncUDPMessage &m, const IPAddress &, uint16_t) { lastSent = m.buf; return m.length(); }
    template <typename... A> size_t writeTo(const uint8_t *, size_t n, A...) { return n; }
    template <typename... A> size_t broadcastTo(const uint8_t *, size_t n, A...) { return n; }
    void close() { if (lastListener == this) { lastListener = nullptr; lastHandler = nullptr; } }
};
