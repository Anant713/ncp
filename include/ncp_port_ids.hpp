#pragma once
#include <cstdint>
#include "ncp_types.hpp"

namespace ncp {

struct NcpPortIds {
    static constexpr PortId PORT_HK   = 0x01;
    static constexpr PortId PORT_CMD  = 0x02;
    static constexpr PortId PORT_TIME = 0x03;
    static constexpr PortId PORT_EVT  = 0x04;

    // Reserved range for future standard ports (optional convention)
    static constexpr PortId PORT_STD_MIN = 0x01;
    static constexpr PortId PORT_STD_MAX = 0x1F;

    // Recommended range for mission-/node-specific ports
    static constexpr PortId PORT_APP_MIN = 0x20;
    static constexpr PortId PORT_APP_MAX = 0xEF;
};

} // namespace ncp
