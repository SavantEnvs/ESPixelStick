// Known-answer self-test for the SD upload path (src/FileMgr.cpp handleFileUpload), built with
// normal flags by build.sh and run by mayhem/test.sh. Prints one line per case; test.sh diffs them
// against mayhem/upload_selftest.expected.
#include "ESPixelStick.h"
#include "FileMgr.hpp"
#include <vector>

extern SdFs sd;
extern fs::FS LittleFS;

static uint32_t fnv(const std::vector<uint8_t> &v) { uint32_t h = 2166136261u; for (auto c : v) { h ^= c; h *= 16777619u; } return h; }
static std::vector<uint8_t> pattern(size_t n, uint8_t seed) { std::vector<uint8_t> p(n); for (size_t i = 0; i < n; i++) p[i] = (uint8_t)(seed + i * 13); return p; }

static void boot() {
    sd.mem.reset(); LittleFS.mem.reset();
    FileMgr.~c_FileMgr(); new (&FileMgr) c_FileMgr();
    JsonDocument cfg; JsonObject root = cfg.to<JsonObject>(); root[(char *)CN_device].to<JsonObject>();
    IsBooting = true; FileMgr.SetConfig(root); IsBooting = false;
}
static void upload(const char *name, const std::vector<uint8_t> &body, size_t chunk, size_t skipAt = (size_t)-1) {
    String fn(name);
    for (size_t off = 0; off < body.size(); off += chunk) {
        size_t n = std::min(chunk, body.size() - off);
        std::vector<uint8_t> buf(body.begin() + off, body.begin() + off + n);
        size_t idx = (off == skipAt) ? off + 1 : off;
        FileMgr.handleFileUpload(fn, idx, buf.data(), n, off + n == body.size(), (uint32_t)body.size());
    }
}
static void report(const char *tc, const char *file) {
    std::string k = MemFS::norm(file);
    auto it = sd.mem.files.find(k);
    std::string names; for (auto &kv : sd.mem.files) names += kv.first + ",";
    String list; FileMgr.ReadFlashFile(String(CN_fseqfilelist) + CN_Dotjson, list);
    JsonDocument d; deserializeJson(d, list);
    printf("%s exists=%d size=%zu hash=%08x sd=[%s] listed=%u\n", tc, it != sd.mem.files.end(),
           it == sd.mem.files.end() ? 0 : it->second.size(), it == sd.mem.files.end() ? 0 : fnv(it->second),
           names.c_str(), (unsigned)d[(char *)CN_files].size());
}

int main() {
    boot(); upload("/show.fseq", pattern(5000, 3), 1000); report("chunked_5000", "/show.fseq");
    boot(); upload("/small.fseq", pattern(10, 1), 10); report("single_chunk", "/small.fseq");
    boot(); upload("/odd.fseq", pattern(4097, 7), 333); report("odd_chunks", "/odd.fseq");
    boot(); upload("/bad.fseq", pattern(3000, 5), 1000, 1000); report("index_gap", "/bad.fseq");
    boot(); upload("/a.fseq", pattern(600, 2), 600); upload("/b.fseq", pattern(700, 4), 350); report("two_files", "/b.fseq");
    return 0;
}
