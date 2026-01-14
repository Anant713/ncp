// include/ncp_types.hpp
#pragma once
#include <cstdint>
#include <cstddef>

namespace ncp {

using NodeId      = uint8_t;
using PortId      = uint16_t;
using InterfaceId = uint8_t;
using Seq         = uint8_t;

static constexpr NodeId NCP_NODE_INVALID   = 0x00;
static constexpr NodeId NCP_NODE_BROADCAST = 0xFF;

// ------------------------------
// Byte buffers (no STL)
// ------------------------------
//
// ByteBuf: mutable byte buffer (used for output buffers / scratch)
// ByteBufConst: read-only byte buffer (used for inputs)
//
// SIZE meaning depends on API context:
// - For inputs: SIZE = number of valid bytes.
// - For outputs: SIZE = capacity in bytes.
//
struct ByteBuf {
    uint8_t* DATA = nullptr;
    size_t   SIZE = 0;
};

struct ByteBufConst {
    const uint8_t* DATA = nullptr;
    size_t         SIZE = 0;
};

// ------------------------------
// Send specification (API input)
// ------------------------------
struct NcpSendSpec {
    NodeId SRC_NODE = NCP_NODE_INVALID;
    NodeId DST_NODE = NCP_NODE_INVALID;

    PortId SRC_PORT = 0;
    PortId DST_PORT = 0;

    bool ACK_REQUESTED = false; // transport receipt ACK requested
};

} // namespace ncp
