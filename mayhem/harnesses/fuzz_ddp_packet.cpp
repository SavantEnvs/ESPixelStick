// Fuzz the DDP (Distributed Display Protocol) UDP input driver (src/input/InputDDP.cpp). On the
// device, c_InputDDP::Begin() listens on UDP port 4048 and installs ProcessReceivedUdpPacket as the
// socket's packet handler; every datagram from the network goes through it. Data PDUs are parsed at
// once (ProcessReceivedData -> OutputMgr.WriteChannelData); other PDUs are buffered and handled from
// the main loop by Process() (status/config queries build a JSON reply sent with sendTo).
//
// Per input: a fresh c_InputDDP is built and started (Begin, with the network up), the input is
// delivered as one datagram through the handler the driver registered, in an exact-size heap buffer
// (so reads past the datagram are ASan reports), and Process() runs the buffered path.
//
// State kept across inputs: the OutputMgr channel buffer (only written here, never read), the
// InputMgr blank timers (restarted, never read) and the shim's last-sent reply (overwritten).
#include "ESPixelStick.h"
#include "input/InputDDP.h"
#include "network/NetworkMgr.hpp"
#include "output/OutputMgr.hpp"
#include <ESPAsyncUDP.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    // libFuzzer always runs one empty input before the corpus, and the driver reads the 10-byte
    // header with no length check (InputDDP.cpp ProcessReceivedUdpPacket), so an empty datagram
    // stops the fuzzer before it starts. Only size 0 is rejected: every 1..9 byte datagram still
    // reaches that same unchecked header read, so the bug stays reachable.
    if (size == 0) return -1;
    NetworkMgr.SetWiFiIsConnected(true);  // Begin() only listens once the network is up
    AsyncUDP::lastListener = nullptr;
    c_InputDDP *ddp = new c_InputDDP(c_InputMgr::e_InputChannelIds::InputPrimaryChannelId,
                                     c_InputMgr::e_InputType::InputType_DDP, OutputMgr.GetBufferSize());
    ddp->Begin();
    if (!AsyncUDP::lastListener || !AsyncUDP::lastHandler) abort();  // no handler registered: harness bug

    uint8_t *buf = (uint8_t *)malloc(size);  // exact size: reads past the datagram are ASan reports
    memcpy(buf, data, size);
    AsyncUDPPacket pkt(buf, size);
    AsyncUDP::lastHandler(pkt);
    ddp->Process();

    free(buf);
    delete ddp;  // ~c_InputDDP closes the socket, which drops the handler
    return 0;
}
