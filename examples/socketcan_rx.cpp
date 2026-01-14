#include <cstdio>
#include <cstdint>
#include <time.h>

#include "ncp.hpp"
#include "links/ncp_link_socketcan.hpp"
#include "ncp_link_socketcan_linux.hpp"

using namespace ncp;

static Status OnRx(void*, const NcpDecoded& pkt) {
    std::printf("[RX] from 0x%02X:%u -> port %u, %zu bytes: ",
                pkt.hdr.SRC_NODE, pkt.hdr.SRC_PORT, pkt.hdr.DST_PORT, pkt.payload.SIZE);
    for (size_t i = 0; i < pkt.payload.SIZE; ++i) {
        std::printf("%02X ", pkt.payload.DATA[i]);
    }
    std::printf("\n");
    return Status::OK;
}

int main() {
    Ncp n;

    NcpConfig cfg{};
    cfg.LOCAL_NODE = 0x01;
    cfg.SYSTEM_BUS_LINK = 1;
    cfg.LIMITS.MAX_LINKS = 1;
    cfg.LIMITS.MAX_PACKET_BYTES = 64; // keep small for demo

    Status s = n.Init(cfg, nullptr);
    if (s != Status::OK) return 1;

    // SocketCAN link
    NcpSocketCanCtx can{};
    NcpSocketCanConfig ccfg{};
    ccfg.LINK_ID = 1;
    ccfg.IFNAME = "vcan0";
    ccfg.MTU_BYTES = 64; // FD-CAN demo
    ccfg.CAN_ID = 0x321;
    ccfg.NONBLOCKING = true;

    s = NcpSocketCanInit(can, ccfg);
    if (s != Status::OK) return 2;

    n.AddLink(NcpMakeSocketCanLink(can));

    // Register port 20
    NcpEndpoint ep{};
    ep.CTX = nullptr;
    ep.ON_PACKET = &OnRx;
    n.RegisterPort(20, ep);

    std::printf("[RX] Listening on vcan0, CAN_ID=0x%X, DST_NODE=0x01, PORT=20\n", ccfg.CAN_ID);

    while (true) {
        n.PollMany(50);
        // tiny sleep to avoid maxing CPU
        struct timespec ts{};
        ts.tv_sec = 0;
        ts.tv_nsec = 5 * 1000 * 1000; // 5 ms
        nanosleep(&ts, nullptr);
    }

    NcpSocketCanClose(can);
    return 0;
}
