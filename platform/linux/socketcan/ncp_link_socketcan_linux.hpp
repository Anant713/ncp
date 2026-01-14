#pragma once

#include "links/ncp_link_socketcan.hpp" // stable API (no linux headers)
#include <cstdint>

namespace ncp {

// Linux implementation context (opaque to callers via stable header)
struct NcpSocketCanCtx {
    int FD = -1;

    NcpSocketCanConfig CFG{};
    NcpLinkInfo INFO{};
};

} // namespace ncp
