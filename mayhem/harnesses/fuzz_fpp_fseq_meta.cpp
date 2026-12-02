// Fuzz FSEQ header parsing in FPP remote mode (src/service/FPPDiscovery.cpp BuildFseqResponse):
// an FPP master POSTs /fpp?path=uploadFile&filename=<f> after uploading a sequence, and the
// firmware opens <f> on the SD card and parses its FSEQ v2 header, sparse ranges and variable
// headers into a JSON reply (c_FPPDiscovery::ProcessPOST). The fuzz input is the .fseq file on the
// SD card (the in-memory MemFS shim); the request is fixed.
#include "ESPixelStick.h"
#include "FileMgr.hpp"
#include "service/FPPDiscovery.h"
#include <ESPAsyncWebServer.h>

extern SdFs sd;

static void bootSd() {
    sd.mem.reset();
    FileMgr.~c_FileMgr();
    new (&FileMgr) c_FileMgr();
    JsonDocument cfg; JsonObject root = cfg.to<JsonObject>(); root[(char *)CN_device].to<JsonObject>();
    IsBooting = true; FileMgr.SetConfig(root); IsBooting = false;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    bootSd();
    sd.mem.files["show.fseq"].assign(data, data + size);

    AsyncWebServerRequest req;
    req.urlStr = "/fpp";
    req.paramList.emplace_back(String("path"), String("uploadFile"));
    req.paramList.emplace_back(String(CN_filename), String("show.fseq"));
    FPPDiscovery.ProcessPOST(&req);
    return 0;
}
