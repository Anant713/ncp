// include/ncp_ports.hpp
#pragma once
#include <cstdint>

#include "ncp_types.hpp"
#include "ncp_status.hpp"
#include "ncp_packet.hpp"

namespace ncp {

// Endpoint callback interface (no virtuals).
// You implement a function like:
//   Status MyHandler(void* CTX, const NcpDecoded& PKT);
// and register it with a CTX pointer (usually `this`).
struct NcpEndpoint {
    void* CTX = nullptr;
    Status (*ON_PACKET)(void* CTX, const NcpDecoded& PKT) = nullptr;
};

class NcpPorts {
public:
    NcpPorts() { Clear(); }

    void Clear() {
        for (int i = 0; i < NCP_MAX_ENTRIES; ++i) {
            mUsed[i] = false;
            mPort[i] = 0;
            mEp[i] = {};
        }
    }

    // Register an endpoint for PORT.
    // If PORT already registered, returns PORT_IN_USE.
    Status Register(PortId PORT, const NcpEndpoint& EP) {
        if (EP.ON_PACKET == nullptr) return Status::BAD_ARG;

        // Reject duplicates
        for (int i = 0; i < NCP_MAX_ENTRIES; ++i) {
            if (mUsed[i] && mPort[i] == PORT) return Status::PORT_IN_USE;
        }

        // Find free slot
        for (int i = 0; i < NCP_MAX_ENTRIES; ++i) {
            if (!mUsed[i]) {
                mUsed[i] = true;
                mPort[i] = PORT;
                mEp[i] = EP;
                return Status::OK;
            }
        }
        return Status::TOO_LARGE; // registry full (use a better status if you want)
    }

    Status Unregister(PortId PORT) {
        for (int i = 0; i < NCP_MAX_ENTRIES; ++i) {
            if (mUsed[i] && mPort[i] == PORT) {
                mUsed[i] = false;
                mPort[i] = 0;
                mEp[i] = {};
                return Status::OK;
            }
        }
        return Status::PORT_UNREG;
    }

    // Returns true and fills OUT if registered.
    bool Find(PortId PORT, NcpEndpoint& OUT) const {
        for (int i = 0; i < NCP_MAX_ENTRIES; ++i) {
            if (mUsed[i] && mPort[i] == PORT) {
                OUT = mEp[i];
                return true;
            }
        }
        return false;
    }

private:
    static constexpr int NCP_MAX_ENTRIES = 64; // keep independent of config for now

    bool        mUsed[NCP_MAX_ENTRIES]{};
    PortId      mPort[NCP_MAX_ENTRIES]{};
    NcpEndpoint mEp[NCP_MAX_ENTRIES]{};
};

} // namespace ncp
