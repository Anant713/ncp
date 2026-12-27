// include/ncp_health.hpp
#pragma once
#include <cstdint>

namespace ncp {

// Health counters: observability + FDIR breadcrumbs.
// Increment only in deterministic places (no fancy logging inside core).
struct NcpHealth {
    // --------------------------
    // RX/TX success
    // --------------------------
    uint32_t RX_OK = 0;
    uint32_t TX_OK = 0;
    uint32_t ACK_TX_OK = 0;
    uint32_t ACK_TX_FAIL = 0;
    uint32_t ACK_RX = 0;

    // --------------------------
    // Decode / integrity failures
    // --------------------------
    uint32_t RX_TOO_SMALL  = 0;
    uint32_t RX_TOO_LARGE  = 0;
    uint32_t RX_PARSE_FAIL = 0;
    uint32_t RX_CRC_FAIL   = 0;
    uint32_t RX_VER_FAIL   = 0;

    // --------------------------
    // Drops (policy / routing / ports)
    // --------------------------
    uint32_t DROP_NOT_ALLOWED = 0; // private-node or policy violations
    uint32_t DROP_NO_ROUTE    = 0;
    uint32_t DROP_PORT_UNREG  = 0;
    uint32_t DROP_QUEUE_FULL  = 0;

    // --------------------------
    // Link / IO
    // --------------------------
    uint32_t TX_FAIL = 0;
    uint32_t RX_FAIL = 0;

    // --------------------------
    // Reliable-mode (future)
    // --------------------------
    uint32_t RETRIES      = 0;
    uint32_t ACK_TIMEOUTS = 0;
    uint32_t DUP_SUPPRESS = 0;

    void Clear() { *this = NcpHealth{}; }
};

} // namespace ncp
