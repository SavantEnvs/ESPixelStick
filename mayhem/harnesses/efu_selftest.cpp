// Known-answer self-test for EFUpdate (src/EFUpdate.cpp), built with normal flags by build.sh and
// run by mayhem/test.sh. Each case feeds a hand-built EFU image and prints one result line:
//   <name> ok=<end()> err=<code> msg=<getError msg> begins=<n> ends=<n> written=<n> cmd=<n> hash=<fnv>
// test.sh diffs these lines against golden values.
#include "ESPixelStick.h"
#include "EFUpdate.h"
#include <vector>

static void put16(std::vector<uint8_t> &v, uint16_t x) { v.push_back(x >> 8); v.push_back(x & 0xff); }
static void put32(std::vector<uint8_t> &v, uint32_t x) { for (int s = 24; s >= 0; s -= 8) v.push_back((x >> s) & 0xff); }
static std::vector<uint8_t> header() { std::vector<uint8_t> v = {'E', 'F', 'U', 0}; put16(v, 1); return v; }
static void record(std::vector<uint8_t> &v, uint16_t type, const std::vector<uint8_t> &payload) {
    put16(v, type); put32(v, (uint32_t)payload.size()); v.insert(v.end(), payload.begin(), payload.end());
}
static std::vector<uint8_t> pattern(size_t n, uint8_t seed) { std::vector<uint8_t> p(n); for (size_t i = 0; i < n; i++) p[i] = (uint8_t)(seed + i * 7); return p; }

static void run(const char *name, const std::vector<uint8_t> &img, size_t chunk) {
    Update.reset();
    EFUpdate efu;
    efu.begin();
    for (size_t off = 0; off < img.size(); off += chunk) {
        size_t n = std::min(chunk, img.size() - off);
        std::vector<uint8_t> buf(img.begin() + off, img.begin() + off + n);
        efu.process(buf.data(), (uint32_t)n);
    }
    String msg;
    uint8_t err = efu.getError(msg);
    bool ok = efu.end();
    printf("%s ok=%d err=%u msg=%s begins=%d ends=%d written=%zu cmd=%d hash=%08x\n", name, ok, err,
           msg.length() ? msg.c_str() : "-", Update.begins, Update.ends, Update.totalWritten, Update.command, Update.hash);
}

int main() {
    // 1. one sketch record, delivered in one chunk (record data ends exactly at the chunk end)
    { auto v = header(); record(v, 1, pattern(100, 1)); run("sketch_one_chunk", v, v.size()); }
    // 2. same image, 16-byte chunks
    { auto v = header(); record(v, 1, pattern(100, 1)); run("sketch_chunk16", v, 16); }
    // 3. filesystem record
    { auto v = header(); record(v, 2, pattern(64, 9)); run("fs_image", v, 1); }
    // 4. bad signature
    { std::vector<uint8_t> v = {'X', 'F', 'U', 0, 0, 1, 0, 1, 0, 0, 0, 1, 0}; run("bad_sig", v, v.size()); }
    // 5. unknown record type
    { auto v = header(); record(v, 7, pattern(4, 0)); run("bad_record", v, v.size()); }
    // 6. record larger than the sketch partition
    { auto v = header(); put16(v, 1); put32(v, 0x7fffffff); run("too_big", v, v.size()); }
    return 0;
}
