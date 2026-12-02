// Fuzz the EFU firmware-update container parser (src/EFUpdate.cpp) the way WebMgr's /updatefw
// upload handler drives it: efu.begin(), then efu.process(chunk, len) once per HTTP body chunk,
// then efu.end(). The flash writer (Update) is the host shim in mayhem/shim.
//
// Input layout: byte 0 picks the chunk size (1..256 bytes, as the async web server delivers the
// body in arbitrary-sized pieces); the remaining bytes are the uploaded .efu file. Every chunk is
// copied into its own exact-size heap buffer so a read past the chunk is an ASan report.
#include "ESPixelStick.h"
#include "EFUpdate.h"
#include <vector>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < 1) return -1;
    const size_t chunk = (size_t)data[0] + 1;
    data++; size--;

    Update.reset();  // per-input state: the shim's flash writer
    EFUpdate efu;
    efu.begin();
    for (size_t off = 0; off < size && !efu.hasError(); off += chunk) {
        size_t n = std::min(chunk, size - off);
        uint8_t *buf = (uint8_t *)malloc(n);
        memcpy(buf, data + off, n);
        efu.process(buf, (uint32_t)n);
        free(buf);
    }
    String msg;
    (void)efu.getError(msg);
    (void)efu.end();
    return 0;
}
