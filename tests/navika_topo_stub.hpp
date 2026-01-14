#pragma once
#include "ncp_topology.hpp"

struct TopoStubCtx {
    bool IS_PRIVATE[256]{};
    ncp::NodeId OWNER[256]{};
    bool BCAST_PORT_ALLOWED[256]{};
};

static inline bool StubIsPrivate(void* ctx, ncp::NodeId node) {
    return static_cast<TopoStubCtx*>(ctx)->IS_PRIVATE[node];
}
static inline ncp::NodeId StubOwnerOf(void* ctx, ncp::NodeId node) {
    return static_cast<TopoStubCtx*>(ctx)->OWNER[node];
}
static inline bool StubBcastAllowed(void* ctx, ncp::PortId port) {
    // Keep tiny: only check low 8 bits for tests (good enough here)
    return static_cast<TopoStubCtx*>(ctx)->BCAST_PORT_ALLOWED[port & 0xFF];
}

static inline ncp::NcpTopology MakeStubTopo(TopoStubCtx& c) {
    ncp::NcpTopology t{};
    t.CTX = &c;
    t.IS_PRIVATE = &StubIsPrivate;
    t.OWNER_OF = &StubOwnerOf;
    t.BCAST_ALLOWED = &StubBcastAllowed;
    return t;
}
