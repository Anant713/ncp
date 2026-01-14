#pragma once
#include <cstdint>
#include "ncp_link.hpp"

namespace ncp {

struct NcpCanConfig {
    InterfaceId LINK_ID = 0;
    uint16_t MTU_BYTES = 8;       // 8 or 64
    uint32_t TX_CAN_ID = 0x100;    // your chosen ID scheme
    uint32_t RX_CAN_ID_MASK = 0;   // optional filtering scheme
    uint32_t RX_CAN_ID_MATCH = 0;
};

// Opaque context type (implementation defines the struct)
struct NcpCanLinkCtx;

NcpLink NcpMakeCanLink(NcpCanLinkCtx* CTX, const NcpCanConfig& CFG);

} // namespace ncp
