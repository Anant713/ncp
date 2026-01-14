#include <cassert>
#include <cstdio>

#include "ncp.hpp"
#include "test_loopback_link.hpp"
#include "navika_topo_stub.hpp"

using namespace ncp;

static Status Sink(void*, const NcpDecoded&) { return Status::OK; }

int main() {
    // Setup NCP node
    Ncp n;
    NcpConfig cfg{};
    cfg.LOCAL_NODE = 0x01;
    cfg.SYSTEM_BUS_LINK = 1;
    cfg.LIMITS.MAX_LINKS = 1;
    cfg.LIMITS.MAX_PACKET_BYTES = 256;

    // Topology: node 0x0A is private, owned by 0x05
    TopoStubCtx topoCtx{};
    topoCtx.IS_PRIVATE[0x0A] = true;
    topoCtx.OWNER[0x0A] = 0x05;

    // Broadcast allowed only on port 42 (example)
    topoCtx.BCAST_PORT_ALLOWED[42] = true;

    NcpTopology topo = MakeStubTopo(topoCtx);

    Status s = n.Init(cfg, &topo);
    assert(s == Status::OK);

    // Link + route
    LoopbackLinkCtx lb{};
    NcpLink link = MakeLoopbackLink(lb, 1, 256);
    s = n.AddLink(link);
    assert(s == Status::OK);

    // Register port 42 sink
    NcpEndpoint ep{};
    ep.CTX = nullptr;
    ep.ON_PACKET = &Sink;
    s = n.RegisterPort(42, ep);
    assert(s == Status::OK);

    // --- Test 1: Broadcast disallowed port ---
    {
        NcpSendSpec spec{};
        spec.SRC_NODE = 0x01;
        spec.DST_NODE = NCP_NODE_BROADCAST;
        spec.SRC_PORT = 1;
        spec.DST_PORT = 7; // not allowlisted
        uint8_t p[1] = {1};
        s = n.Send(spec, ByteBufConst{p, 1});
        assert(s == Status::NOT_ALLOWED);
        assert(n.GetHealth().DROP_NOT_ALLOWED >= 1);
    }

    // --- Test 2: Broadcast allowed port ---
    {
        NcpSendSpec spec{};
        spec.SRC_NODE = 0x01;
        spec.DST_NODE = NCP_NODE_BROADCAST;
        spec.SRC_PORT = 1;
        spec.DST_PORT = 42; // allowlisted
        uint8_t p[2] = {9,9};
        s = n.Send(spec, ByteBufConst{p, 2});
        assert(s == Status::OK);
        (void)n.PollMany(10);
        assert(n.GetHealth().TX_OK >= 1);
    }

    // --- Test 3: Private node TX blocked for non-owner ---
    {
        // Route private node somewhere (doesn't matter; should be blocked before route write)
        s = n.SetRoute(0x0A, 1);
        assert(s == Status::OK);

        NcpSendSpec spec{};
        spec.SRC_NODE = 0x01; // NOT owner (owner is 0x05)
        spec.DST_NODE = 0x0A; // private
        spec.SRC_PORT = 1;
        spec.DST_PORT = 42;
        uint8_t p[1] = {3};
        s = n.Send(spec, ByteBufConst{p, 1});
        assert(s == Status::NOT_ALLOWED);
    }

    std::printf("NCP policy tests: OK\n");
    return 0;
}
