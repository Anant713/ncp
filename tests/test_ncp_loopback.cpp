#include <cassert>
#include <cstdint>
#include <cstring>
#include <cstdio>

#include "ncp.hpp"
#include "test_loopback_link.hpp"

using namespace ncp;

struct RxCapture {
    int CALLS = 0;
    uint8_t LAST[64]{};
    size_t LAST_LEN = 0;
};

static Status OnPort(void* ctx, const NcpDecoded& pkt) {
    auto* cap = static_cast<RxCapture*>(ctx);
    cap->CALLS++;
    cap->LAST_LEN = pkt.payload.SIZE;
    if (cap->LAST_LEN > sizeof(cap->LAST)) cap->LAST_LEN = sizeof(cap->LAST);
    std::memcpy(cap->LAST, pkt.payload.DATA, cap->LAST_LEN);
    return Status::OK;
}

int main() {
    // Create NCP node
    Ncp ncp;
    NcpConfig cfg{};
    cfg.LOCAL_NODE = 0x01;
    cfg.SYSTEM_BUS_LINK = 1;
    cfg.LIMITS.MAX_LINKS = 1;
    cfg.LIMITS.MAX_PACKET_BYTES = 256;

    Status s = ncp.Init(cfg, nullptr);
    assert(s == Status::OK);

    // Add loopback link
    LoopbackLinkCtx lb{};
    NcpLink link = MakeLoopbackLink(lb, 1, 256);
    s = ncp.AddLink(link);
    assert(s == Status::OK);

    // Route local node to loopback link (so Send() transmits)
    s = ncp.SetRoute(0x01, 1);
    assert(s == Status::OK);

    // Register port 20
    RxCapture cap{};
    NcpEndpoint ep{};
    ep.CTX = &cap;
    ep.ON_PACKET = &OnPort;

    s = ncp.RegisterPort(20, ep);
    assert(s == Status::OK);

    // Send packet to ourselves
    uint8_t payload[5] = {1,2,3,4,5};
    NcpSendSpec spec{};
    spec.SRC_NODE = 0x01;
    spec.DST_NODE = 0x01;
    spec.SRC_PORT = 10;
    spec.DST_PORT = 20;
    spec.ACK_REQUESTED = false;

    s = ncp.Send(spec, ByteBufConst{payload, 5});
    assert(s == Status::OK);

    // Poll and deliver
    s = ncp.PollMany(10);
    assert(s == Status::OK || s == Status::NO_DATA);

    assert(cap.CALLS == 1);
    assert(cap.LAST_LEN == 5);
    for (int i = 0; i < 5; ++i) assert(cap.LAST[i] == payload[i]);

    const auto& h = ncp.GetHealth();
    assert(h.TX_OK == 1);
    assert(h.RX_OK == 1);

    std::printf("NCP loopback test: OK\n");
    return 0;
}
