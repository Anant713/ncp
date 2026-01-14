#include <cstdio>
#include <cstdint>
#include <unistd.h>

#include "ncp.hpp"
#include "links/ncp_link_socketcan.hpp"
#include "ncp_link_socketcan_linux.hpp"

using namespace ncp;

int main() {
    Ncp n;

    NcpConfig cfg{};
    cfg.LOCAL_NODE = 0x02;
    cfg.SYSTEM_BUS_LINK = 1;
    cfg.LIMITS.MAX_LINKS = 1;
    cfg.LIMITS.MAX_PACKET_BYTES = 64;

    Status s = n.Init(cfg, nullptr);
    if (s != Status::OK) return 1;

    NcpSocketCanCtx can{};
    NcpSocketCanConfig ccfg{};
    ccfg.LINK_ID = 1;
    ccfg.IFNAME = "vcan0";
    ccfg.MTU_BYTES = 64;
    ccfg.CAN_ID = 0x321;
    ccfg.NONBLOCKING = true;

    s = NcpSocketCanInit(can, ccfg);
    if (s != Status::OK) return 2;

    n.AddLink(NcpMakeSocketCanLink(can));

    // Route to node 0x01 via link 1
    n.SetRoute(0x01, 1);

    // Payload must fit in MTU (8) minus header+crc in your current packet format,
    // so keep payload tiny for now.
    uint8_t payload[2] = {0xAB, 0xCD};

    NcpSendSpec spec{};
    spec.SRC_NODE = 0x02;
    spec.DST_NODE = 0x01;
    spec.SRC_PORT = 10;
    spec.DST_PORT = 20;
    spec.ACK_REQUESTED = false;

    s = n.Send(spec, ByteBufConst{payload, sizeof(payload)});
    std::printf("[TX] send status=%d\n", static_cast<int>(s));

    NcpSocketCanClose(can);
    return (s == Status::OK) ? 0 : 3;
}
