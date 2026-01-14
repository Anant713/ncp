// include/ncp_link.hpp
#pragma once
#include <cstdint>
#include <cstddef>

#include "ncp_types.hpp"
#include "ncp_status.hpp"

namespace ncp {

// Link info used by NCP for MTU decisions and policy.
struct NcpLinkInfo {
    InterfaceId LINK_ID = 0;
    uint16_t    MTU_BYTES = 8;          // 8 for CAN, 64 for CAN-FD, etc.
    bool        FRAG_ALLOWED = false;   // reserved for later fragmentation support
};

// A single received frame (data + length).
// DATA points into a buffer owned by the link driver OR into a buffer provided by NCP,
// depending on your driver design. For simplicity, NCP will provide a RX scratch buffer
// and ask the driver to fill it (see TRY_READ below).
struct NcpRxFrame {
    uint8_t* DATA = nullptr;
    uint16_t CAPACITY = 0;
    uint16_t LEN = 0;
};

// A link driver interface: no virtuals, just function pointers + context.
struct NcpLink {
    void* CTX = nullptr;

    // Return static info about this link.
    NcpLinkInfo (*INFO)(void* CTX) = nullptr;

    // Try to read one frame into OUT.
    // - OUT.DATA / OUT.CAPACITY provided by caller (NCP).
    // - On Status::OK, set OUT.LEN to received length.
    // - On Status::NO_DATA, nothing available right now.
    Status (*TRY_READ)(void* CTX, NcpRxFrame& OUT) = nullptr;

    // Write one frame (LEN bytes). LEN must be <= MTU_BYTES.
    Status (*TRY_WRITE)(void* CTX, const uint8_t* DATA, uint16_t LEN) = nullptr;
};

// Safe helper wrappers (avoid null pointer calls)
static inline NcpLinkInfo NcpLinkGetInfo(const NcpLink& L) {
    if (!L.INFO) return {};
    return L.INFO(L.CTX);
}

static inline Status NcpLinkTryRead(const NcpLink& L, NcpRxFrame& OUT) {
    if (!L.TRY_READ) return Status::BAD_ARG;
    return L.TRY_READ(L.CTX, OUT);
}

static inline Status NcpLinkTryWrite(const NcpLink& L, const uint8_t* DATA, uint16_t LEN) {
    if (!L.TRY_WRITE) return Status::BAD_ARG;
    return L.TRY_WRITE(L.CTX, DATA, LEN);
}

} // namespace ncp
