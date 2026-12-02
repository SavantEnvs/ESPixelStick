// Known-answer self-test for the DDP UDP input driver (src/input/InputDDP.cpp), built with normal
// flags by build.sh and run by mayhem/test.sh. Each case starts a fresh c_InputDDP, delivers one
// datagram through the packet handler the driver registered, runs Process(), and prints:
//   <case> pkts=<n> bytes=<n> errors=<n> lasterr=<msg> out=<offset:byte,... of the channel buffer>
//          reply=<flags1/id/dataLen of the reply header> json=<reply JSON without Utilization>
// test.sh diffs these lines against mayhem/ddp_selftest.expected.
#include "ESPixelStick.h"
#include "input/InputDDP.h"
#include "network/NetworkMgr.hpp"
#include "output/OutputMgr.hpp"
#include <ESPAsyncUDP.h>
#include <string>
#include <vector>

static std::vector<uint8_t> pdu(uint8_t flags1, uint8_t id, uint32_t offset, uint16_t len,
                                const std::vector<uint8_t> &payload) {
    std::vector<uint8_t> v = {flags1, 0, 1, id};
    for (int s = 24; s >= 0; s -= 8) v.push_back((offset >> s) & 0xff);  // network order
    v.push_back(len >> 8); v.push_back(len & 0xff);
    v.insert(v.end(), payload.begin(), payload.end());
    return v;
}

static void run(const char *tc, const std::vector<uint8_t> &dgram) {
    NetworkMgr.SetWiFiIsConnected(true);
    OutputMgr.ClearBuffer();
    AsyncUDP::lastSent.clear();
    c_InputDDP ddp(c_InputMgr::e_InputChannelIds::InputPrimaryChannelId,
                   c_InputMgr::e_InputType::InputType_DDP, OutputMgr.GetBufferSize());
    ddp.Begin();
    // The driver copies a full DDP_packet_t for buffered PDUs; give it zeroed room behind the datagram.
    std::vector<uint8_t> room(dgram); room.resize(dgram.size() + 2048, 0);
    AsyncUDPPacket pkt(room.data(), dgram.size());
    AsyncUDP::lastHandler(pkt);
    ddp.Process();

    JsonDocument st; JsonObject so = st.to<JsonObject>(); ddp.GetStatus(so);
    JsonObject d = so["ddp"];
    std::string out;
    uint8_t *ob = OutputMgr.ISR_GetBufferAddress();
    for (uint32_t i = 0; i < OutputMgr.GetBufferSize(); i++)
        if (ob[i]) { char b[24]; snprintf(b, sizeof b, "%s%u:%02x", out.empty() ? "" : ",", i, ob[i]); out += b; }
    std::string reply = "-", json = "-";
    auto &s = AsyncUDP::lastSent;
    if (s.size() >= 10) {
        char b[64]; snprintf(b, sizeof b, "%02x/%u/%u", s[0], s[3], (unsigned)(s[8] << 8 | s[9])); reply = b;
        JsonDocument r;
        if (deserializeJson(r, (const char *)s.data() + 10, s.size() - 10)) json = "unparsable";
        else {
            for (JsonPair kv : r.as<JsonObject>()) kv.value().as<JsonObject>().remove("Utilization");
            json.clear(); serializeJson(r, json);
        }
    }
    printf("%s pkts=%u bytes=%.4f errors=%u lasterr=%s out=%s reply=%s json=%s\n", tc,
           d["packetsreceived"].as<unsigned>(), d["bytesreceived"].as<double>(), d["errors"].as<unsigned>(),
           d["lasterror"].as<String>().length() ? d["lasterror"].as<String>().c_str() : "-",
           out.empty() ? "-" : out.c_str(), reply.c_str(), json.c_str());
}

int main() {
    const uint32_t N = OutputMgr.GetBufferSize();
    run("data_push", pdu(0x41, 1, 0, 6, {1, 2, 3, 4, 5, 6}));
    run("data_offset", pdu(0x40, 1, 10, 3, {0xaa, 0xbb, 0xcc}));
    run("bad_version", pdu(0x81, 1, 0, 2, {7, 8}));
    run("offset_past_end", pdu(0x41, 1, N, 2, {7, 8}));
    run("clamped_at_end", pdu(0x41, 1, N - 2, 4, {0x11, 0x22, 0x33, 0x44}));
    run("query_status", pdu(0x42, 251, 0, 0, {}));
    run("query_config", pdu(0x42, 250, 0, 0, {}));
    run("query_unknown", pdu(0x42, 7, 0, 0, {}));
    run("reply_ignored", pdu(0x44, 251, 0, 0, {}));
    return 0;
}
