// include/ncp_config.hpp
#pragma once
#include <cstdint>
#include "ncp_types.hpp"

namespace ncp {

// ==============================
// Deterministic limits (no malloc)
// ==============================
//
// These are compile/runtime configuration values used to size fixed buffers.
// Keep them identical across nodes if you want uniform behavior.
// Each node can still choose different values if needed.
//
struct NcpLimits {
    uint16_t MAX_PACKET_BYTES        = 256; // encoded packet bytes (header + payload + crc)
    uint16_t MAX_PAYLOAD_BYTES       = 200; // application payload bytes (before fragmentation)
    uint8_t  MAX_LINKS               = 4;   // number of ILink instances registered
    uint8_t  MAX_PORTS               = 32;  // max registered ports/services

    // If you later implement queue-based delivery:
    uint8_t  MAX_QUEUE_DEPTH_PER_PORT = 8;

    // For later reliability / buffering:
    uint8_t  MAX_TX_INFLIGHT          = 4;  // max outstanding reliable packets (if used)
};

// ==============================
// Reliable mode config (future)
// ==============================
struct NcpReliableConfig {
    uint32_t ACK_TIMEOUT_MS = 200;
    uint8_t  MAX_RETRIES    = 3;
};

// ==============================
// NCP main config
// ==============================
struct NcpConfig {
    NodeId LOCAL_NODE = NCP_NODE_INVALID;

    // Used by policy to enforce "no private node packets on bus".
    // E.g., your CAN system bus link id.
    InterfaceId SYSTEM_BUS_LINK = 0;

    NcpLimits LIMITS{};
    NcpReliableConfig RELIABLE{};
};

} // namespace ncp
