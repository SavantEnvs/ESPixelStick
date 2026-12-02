// Host shim of the ESPAsyncWebServer request surface the firmware's HTTP handlers use. A request
// is built by the harness (url + parameters + headers); send() records the response.
#pragma once
#include <Arduino.h>
#include <vector>
#include <FS.h>

class AsyncWebParameter {
public:
    AsyncWebParameter(const String &n, const String &v, bool post = false, bool file = false) : n_(n), v_(v), post_(post), file_(file) {}
    const String &name() const { return n_; }
    const String &value() const { return v_; }
    bool isPost() const { return post_; }
    bool isFile() const { return file_; }
    size_t size() const { return v_.length(); }
private:
    String n_, v_; bool post_, file_;
};
typedef AsyncWebParameter AsyncWebHeader;
typedef const AsyncWebParameter *AsyncWebParameterPtr;

class AsyncWebServerResponse {
public:
    int code = 0; String type, body;
    void addHeader(const String &, const String &) {}
};
class AsyncResponseStream : public AsyncWebServerResponse, public Print {};

class AsyncWebServerRequest {
public:
    String urlStr;
    std::vector<AsyncWebParameter> paramList, headerList;
    int sentCode = 0; String sentType, sentBody; int sends = 0;

    const String &url() const { return urlStr; }
    size_t params() const { return paramList.size(); }
    const AsyncWebParameter *getParam(size_t i) const { return i < paramList.size() ? &paramList[i] : nullptr; }
    bool hasParam(const String &n, bool post = false, bool file = false) const { return getParam(n, post, file) != nullptr; }
    const AsyncWebParameter *getParam(const String &n, bool post = false, bool file = false) const {
        for (auto &p : paramList) if (p.name() == n && p.isPost() == post && p.isFile() == file) return &p;
        return nullptr;
    }
    bool hasArg(const char *n) const { return hasParam(String(n)); }
    String arg(const String &n) const { auto p = getParam(n); return p ? p->value() : String(); }
    size_t headers() const { return headerList.size(); }
    bool hasHeader(const String &n) const { return getHeader(n) != nullptr; }
    const AsyncWebHeader *getHeader(const String &n) const { for (auto &h : headerList) if (h.name().equalsIgnoreCase(n)) return &h; return nullptr; }
    const AsyncWebHeader *getHeader(size_t i) const { return i < headerList.size() ? &headerList[i] : nullptr; }
    void send(int code, const String &type = String(), const String &content = String()) { sentCode = code; sentType = type; sentBody = content; sends++; }
    void send(fs::FS &fs, const String &path, const String &type = String()) { File f = fs.open(path, "r"); send(f ? 200 : 404, type, f ? f.readString() : String()); }
    void send(AsyncWebServerResponse *r) { sentCode = r->code; sentType = r->type; sentBody = r->body; sends++; delete r; }
    AsyncWebServerResponse *beginResponse(int code, const String &type = String(), const String &content = String()) { auto r = new AsyncWebServerResponse; r->code = code; r->type = type; r->body = content; return r; }
    AsyncResponseStream *beginResponseStream(const String &type) { auto r = new AsyncResponseStream; r->code = 200; r->type = type; return r; }
    String methodToString() const { return String("GET"); }
    int method() const { return 1; }
    String contentType() const { return String(); }
    size_t contentLength() const { return 0; }
};
typedef std::function<void(AsyncWebServerRequest *)> ArRequestHandlerFunction;
