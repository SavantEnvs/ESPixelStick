// Known-answer self-test for FSEQ header parsing over FPP (src/service/FPPDiscovery.cpp
// ProcessPOST -> BuildFseqResponse), built with normal flags by build.sh and run by mayhem/test.sh.
// Each case puts an FSEQ v2 file on the in-memory SD card, POSTs path=uploadFile&filename=<f>,
// and prints "<case> code=<http status> body=<json>"; test.sh diffs against the golden file.
#include "ESPixelStick.h"
#include "FileMgr.hpp"
#include "service/FPPDiscovery.h"
#include <ESPAsyncWebServer.h>
#include <vector>

extern SdFs sd;

static void bootSd() {
    sd.mem.reset();
    FileMgr.~c_FileMgr(); new (&FileMgr) c_FileMgr();
    JsonDocument cfg; JsonObject root = cfg.to<JsonObject>(); root[(char *)CN_device].to<JsonObject>();
    IsBooting = true; FileMgr.SetConfig(root); IsBooting = false;
}
static void le(std::vector<uint8_t> &v, uint64_t x, int n) { for (int i = 0; i < n; i++) v.push_back((x >> (8 * i)) & 0xff); }
// FSEQ v2.0 header (32 bytes) + optional compressed-block table, sparse ranges and variable headers.
static std::vector<uint8_t> fseq(uint32_t channels, uint32_t frames, uint8_t step,
                                 const std::vector<std::pair<uint32_t, uint32_t>> &ranges,
                                 const std::vector<std::pair<std::string, std::string>> &vars) {
    std::vector<uint8_t> v = {'P', 'S', 'E', 'Q'};
    size_t varOff = 32 + 6 * ranges.size();
    size_t varLen = 0; for (auto &h : vars) varLen += 4 + h.second.size() + 1;
    le(v, varOff + varLen, 2); v.push_back(0); v.push_back(2); le(v, varOff, 2);
    le(v, channels, 4); le(v, frames, 4); v.push_back(step); v.push_back(0);
    v.push_back(0); v.push_back(0); v.push_back((uint8_t)ranges.size()); v.push_back(0);
    le(v, 0x0102030405060708ull, 8);
    for (auto &r : ranges) { le(v, r.first, 3); le(v, r.second, 3); }
    for (auto &h : vars) { le(v, 4 + h.second.size() + 1, 2); v.push_back(h.first[0]); v.push_back(h.first[1]); v.insert(v.end(), h.second.begin(), h.second.end()); v.push_back(0); }
    for (uint32_t i = 0; i < channels * frames; i++) v.push_back((uint8_t)i);
    return v;
}
static void run(const char *tc, const char *fname, const std::vector<uint8_t> *file) {
    bootSd();
    if (file) sd.mem.files[MemFS::norm(fname)] = *file;
    AsyncWebServerRequest req;
    req.urlStr = "/fpp";
    req.paramList.emplace_back(String("path"), String("uploadFile"));
    req.paramList.emplace_back(String(CN_filename), String(fname));
    FPPDiscovery.ProcessPOST(&req);
    printf("%s code=%d body=%s\n", tc, req.sentCode, req.sentBody.c_str());
}

int main() {
    auto plain = fseq(6, 4, 25, {}, {});
    run("plain", "plain.fseq", &plain);
    auto sparse = fseq(12, 2, 50, {{100, 12}}, {});
    run("sparse_range", "sparse.fseq", &sparse);
    auto meta = fseq(3, 1, 20, {}, {{"sp", std::string("\0xLights", 8)}});
    run("var_header", "meta.fseq", &meta);
    run("missing_file", "nope.fseq", nullptr);
    return 0;
}
