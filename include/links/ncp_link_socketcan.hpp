#pragma once
#include <cstdint>
#include "ncp_link.hpp"
#include "ncp_status.hpp"

namespace ncp {

struct NcpSocketCanConfig {
    InterfaceId LINK_ID = 1;
    const char* IFNAME = "vcan0";

    // 8 for classic CAN, 64 for CAN-FD (if you implement canfd_frame later)
    uint16_t MTU_BYTES = 8;

    // CAN identifier used to carry NCP frames (simple v1 approach)
    uint32_t CAN_ID = 0x321;

    bool NONBLOCKING = true;
};

struct NcpSocketCanCtx;  // opaque (defined in platform/linux/socketcan)

Status NcpSocketCanInit(NcpSocketCanCtx& CTX, const NcpSocketCanConfig& CFG);
void   NcpSocketCanClose(NcpSocketCanCtx& CTX);

// After init, returns an NcpLink whose callbacks use CTX.
NcpLink NcpMakeSocketCanLink(NcpSocketCanCtx& CTX);

} // namespace ncp
