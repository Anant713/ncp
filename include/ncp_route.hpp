// include/ncp_route.hpp
#pragma once
#include <cstdint>

#include "ncp_types.hpp"
#include "ncp_status.hpp"

namespace ncp {

// Static routing table: maps destination NodeId -> output LinkId.
// Deterministic and simple for CubeSat networks.
class NcpRouteTable {
public:
    NcpRouteTable() { Clear(); }

    void Clear() {
        for (int i = 0; i < 256; ++i) {
            mRoute[i] = NCP_NO_ROUTE;
        }
    }

    Status SetRoute(NodeId DST_NODE, InterfaceId OUT_LINK) {
        if (DST_NODE == NCP_NODE_INVALID) return Status::BAD_ARG;
        mRoute[DST_NODE] = OUT_LINK;
        return Status::OK;
    }

    bool GetRoute(NodeId DST_NODE, InterfaceId& OUT_LINK) const {
        const InterfaceId v = mRoute[DST_NODE];
        if (v == NCP_NO_ROUTE) return false;
        OUT_LINK = v;
        return true;
    }

private:
    static constexpr InterfaceId NCP_NO_ROUTE = 0xFF;
    InterfaceId mRoute[256]{};
};

} // namespace ncp
