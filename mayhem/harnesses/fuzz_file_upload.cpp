// Fuzz the SD-card file-upload path (src/FileMgr.cpp: handleFileUpload, handleFileUploadNewFile,
// OpenSdFile, WriteSdFileBuf, CloseSdFile, DeleteSdFile, BuildFseqList) the way WebMgr's /upload
// and FPP's /fpp?path=uploadFile handlers drive it: ESPAsyncWebServer calls
// FileMgr.handleFileUpload(filename, index, data, len, final, total) once per body chunk.
// The SD card is the in-memory MemFS shim (mayhem/shim/SdFat.h).
//
// Input: a sequence of upload callbacks, each
//   u8 flags   bit0 = final, bit1 = keep the running index (else use the u16 below), bit2 = new name
//   u16 index  (little endian; only used when bit1 is clear)
//   u8 nlen    filename length, then nlen filename bytes (only when bit2 is set)
//   u16 len    chunk length, then that many data bytes (clamped to what is left)
// Every chunk is copied to an exact-size heap buffer so over-reads are ASan reports.
#include "ESPixelStick.h"
#include "FileMgr.hpp"
#include <vector>

extern SdFs sd;

struct Reader {
    const uint8_t *p; size_t n;
    bool u8(uint8_t &v) { if (!n) return false; v = *p++; n--; return true; }
    bool u16(uint16_t &v) { uint8_t a, b; if (!u8(a) || !u8(b)) return false; v = a | (b << 8); return true; }
    size_t take(const uint8_t *&out, size_t want) { size_t k = std::min(want, n); out = p; p += k; n -= k; return k; }
};

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    // Per-input state: an empty SD card and a fresh file manager (its open-file table and upload
    // bookkeeping), constructed in place over the global the firmware code refers to.
    sd.mem.reset();
    FileMgr.~c_FileMgr();
    new (&FileMgr) c_FileMgr();
    // Boot-time SD bring-up through the public config path (main.cpp's boot sequence):
    // SetConfig while IsBooting -> StartSdCard -> SetSpiIoPins -> sd.begin() succeeds on the shim.
    {
        JsonDocument cfg;
        JsonObject root = cfg.to<JsonObject>();
        root[(char *)CN_device].to<JsonObject>();
        IsBooting = true;
        FileMgr.SetConfig(root);
        IsBooting = false;
    }

    Reader r{data, size};
    String name("/seq.fseq");
    size_t running = 0;
    for (int calls = 0; calls < 64 && r.n; calls++) {
        uint8_t flags; uint16_t index = 0, len;
        if (!r.u8(flags)) break;
        if (!(flags & 2) && !r.u16(index)) break;
        if (flags & 4) {
            uint8_t nlen; const uint8_t *np;
            if (!r.u8(nlen)) break;
            size_t k = r.take(np, nlen);
            name = String((const char *)np, k);
        }
        if (!r.u16(len)) break;
        const uint8_t *dp;
        size_t k = r.take(dp, len);
        size_t idx = (flags & 2) ? running : index;
        uint8_t *buf = (uint8_t *)malloc(k ? k : 1);
        memcpy(buf, dp, k);
        FileMgr.handleFileUpload(name, idx, buf, k, flags & 1, (uint32_t)(idx + k));
        free(buf);
        running = idx + k;
    }
    return 0;
}
