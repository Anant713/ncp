// include/ncp_topology.hpp
#pragma once
#include <cstdint>
#include "ncp_types.hpp"

namespace ncp {

// Topology is the shared "truth table" used for policy decisions:
// - Is a node private?
// - If private, who owns it?
// - Which ports allow broadcast?
//
// function pointers + context.
struct NcpTopology {
    void* CTX = nullptr;

    // Return true if NODE is private (not globally addressable).
    bool (*IS_PRIVATE)(void* CTX, NodeId NODE) = nullptr;

    // If NODE is private, return owning public gateway NodeId.
    // If not private, may return NCP_NODE_INVALID.
    NodeId (*OWNER_OF)(void* CTX, NodeId NODE) = nullptr;

    // Return true if DST_PORT is allowed to be used with broadcast dst node (0xFF).
    bool (*BCAST_ALLOWED)(void* CTX, PortId DST_PORT) = nullptr;
};

// Helpers (safe defaults when TOPO is null)
static inline bool NcpIsPrivate(const NcpTopology* TOPO, NodeId NODE) {
    if (!TOPO || !TOPO->IS_PRIVATE) return false;
    return TOPO->IS_PRIVATE(TOPO->CTX, NODE);
}

static inline NodeId NcpOwnerOf(const NcpTopology* TOPO, NodeId NODE) {
    if (!TOPO || !TOPO->OWNER_OF) return NCP_NODE_INVALID;
    return TOPO->OWNER_OF(TOPO->CTX, NODE);
}

static inline bool NcpBcastAllowed(const NcpTopology* TOPO, PortId DST_PORT) {
    if (!TOPO || !TOPO->BCAST_ALLOWED) return false;
    return TOPO->BCAST_ALLOWED(TOPO->CTX, DST_PORT);
}

} // namespace ncp
