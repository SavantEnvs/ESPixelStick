// Stand-ins for the firmware managers FileMgr.cpp talks to but that are not under test here
// (output drivers, input drivers, networking). They keep only the state FileMgr reads: the output
// buffer FileMgr borrows as its SD write buffer, sized exactly as the real one (OM_MAX_NUM_CHANNELS).
#include "ESPixelStick.h"
#include "FileMgr.hpp"
#include "output/OutputMgr.hpp"
#include "input/InputMgr.hpp"
#include "network/NetworkMgr.hpp"
#include "input/InputFPPRemote.h"

static uint8_t *g_outputBuffer;

c_OutputMgr::c_OutputMgr() {
    g_outputBuffer = (uint8_t *)malloc(GetBufferSize());  // heap, exact size: ASan sees overruns
    pOutputBuffer = g_outputBuffer;
    memset(pOutputBuffer, 0, GetBufferSize());
}
c_OutputMgr::~c_OutputMgr() {}
void c_OutputMgr::PauseOutputs(bool) {}
void c_OutputMgr::ClearBuffer() { memset(pOutputBuffer, 0, GetBufferSize()); }
// Input drivers (DDP) hand received channel data here. Like the real one (src/output/OutputMgr.cpp)
// it rejects a write past the channel buffer or of zero channels, then copies ChannelCount bytes from
// the caller's pointer into the heap output buffer, so a driver that passes a short source shows up
// as an ASan over-read. The real one splits the copy across the output drivers; none exist here.
void c_OutputMgr::WriteChannelData(uint32_t StartChannelId, uint32_t ChannelCount, uint8_t *pSourceData) {
    if (OutputIsPaused) return;
    if ((uint64_t(StartChannelId) + ChannelCount) > GetBufferSize() || 0 == ChannelCount) return;
    memcpy(&pOutputBuffer[StartChannelId], pSourceData, ChannelCount);
}
c_OutputMgr OutputMgr;

c_InputMgr::c_InputMgr() {}
c_InputMgr::~c_InputMgr() {}
void c_InputMgr::SetOperationalState(bool) {}
c_InputMgr InputMgr;

c_NetworkMgr::c_NetworkMgr() {}
c_NetworkMgr::~c_NetworkMgr() {}
c_NetworkMgr NetworkMgr;
void c_NetworkMgr::SetWiFiIsConnected(bool newState) { IsWiFiConnected = newState; }

c_ExternalInput::c_ExternalInput() {}
c_WiFiDriver::c_WiFiDriver() {}
c_WiFiDriver::~c_WiFiDriver() {}
c_ApCredentials::c_ApCredentials() {}
c_ApCredentials::~c_ApCredentials() {}
IPAddress c_NetworkMgr::GetlocalIP() { return IPAddress(192, 168, 1, 50); }
void c_OutputMgr::GetConfig(String &Response) { Response = "{}"; }

// FPP remote-play input driver: FPPDiscovery only reaches it once an FPP input channel has
// registered itself (SetInputFPPRemotePlayFile), which the harnesses never do. Defined so the
// vtable/typeinfo UBSan's vptr check needs exist; none of these run.
c_InputFPPRemote::~c_InputFPPRemote() {}
void c_InputFPPRemote::Begin() {}
bool c_InputFPPRemote::SetConfig(JsonObject &) { return false; }
void c_InputFPPRemote::GetConfig(JsonObject &) {}
void c_InputFPPRemote::GetStatus(JsonObject &) {}
void c_InputFPPRemote::ClearStatistics() {}
void c_InputFPPRemote::Process() {}
void c_InputFPPRemote::SetBufferInfo(uint32_t) {}
void c_InputFPPRemote::ProcessButtonActions(c_ExternalInput::InputValue_t) {}
void c_InputFPPRemote::SetOperationalState(bool) {}
void c_InputFPPRemote::SetBlankTimerIsRunning(bool) {}
void c_InputFPPRemote::StartPlaying(String &, time_t, bool) {}
void c_InputFPPRemote::StopPlaying() {}
void c_InputFPPRemote::FppSyncRemoteFilePlay(String &, uint32_t) {}
void c_InputFPPRemote::GetFppRemotePlayStatus(JsonObject &) {}
bool c_InputFPPRemote::IsIdle() { return true; }
bool c_InputFPPRemote::AllowedToPlayRemoteFile() { return true; }
