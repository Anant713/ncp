// include/ncp.hpp
#pragma once
#include <cstdint>
#include <cstddef>

#include "ncp_status.hpp"
#include "ncp_types.hpp"
#include "ncp_config.hpp"
#include "ncp_crc.hpp"
#include "ncp_packet.hpp"
#include "ncp_link.hpp"
#include "ncp_route.hpp"
#include "ncp_ports.hpp"
#include "ncp_topology.hpp"
#include "ncp_health.hpp"

namespace ncp {

// Main NCP object.
// One instance per node/MCU.
class Ncp {
public:
    Ncp();

    // Initialize NCP with local node id, limits, etc.
    // TOPO may be null (then all nodes treated as public; broadcast disallowed by default).
    Status Init(const NcpConfig& CFG, const NcpTopology* TOPO = nullptr);

    bool IsInit() const { return mInit; }

    // Add a physical link (CAN, UART framed, RS485 framed, etc.).
    // Each link provides function pointers to read/write frames and report MTU.
    Status AddLink(const NcpLink& LINK);

    // Configure static routing: dst node -> out link id.
    Status SetRoute(NodeId DST_NODE, InterfaceId OUT_LINK);

    // Register a local service endpoint for a destination port.
    Status RegisterPort(PortId PORT, const NcpEndpoint& EP);
    Status UnregisterPort(PortId PORT);

    // Send a payload as an NCP packet (no fragmentation in v1).
    // ACK_REQUESTED may be set; reliable behavior is implemented later.
    Status Send(const NcpSendSpec& SPEC, ByteBufConst PAYLOAD);

    // Poll RX once: attempts to read at most one frame from each link and process it.
    // Call repeatedly from your comm task/main loop.
    Status PollOnce();

    // Poll RX until no more data available on any link (bounded by MAX_STEPS to prevent hogging).
    Status PollMany(uint32_t MAX_STEPS);

    // Health access
    const NcpHealth& GetHealth() const { return mHealth; }
    void GetHealthSnapshot(NcpHealth& OUT) const { OUT = mHealth; }
    void ClearHealth() { mHealth.Clear(); }

private:
    // Find link index by LINK_ID. Returns -1 if not found.
    int FindLinkIndex(InterfaceId LINK_ID) const;

    // Policy checks (private nodes, broadcast restrictions)
    bool IsTxAllowed(const NcpHeader& HDR, InterfaceId OUT_LINK) const;
    bool IsRxAllowed(const NcpHeader& HDR, InterfaceId IN_LINK) const;

    // Local delivery (port demux)
    Status DeliverLocal(const NcpDecoded& PKT);

    // Forwarding (route + link write)
    Status Forward(ByteBufConst ENCODED, const NcpHeader& HDR);

private:
    bool mInit = false;

    NcpConfig mCfg{};
    const NcpTopology* mTopo = nullptr;

    // Links
    static constexpr uint8_t NCP_MAX_LINKS_INTERNAL = 8; // hard cap; also bounded by CFG.LIMITS.MAX_LINKS
    NcpLink mLinks[NCP_MAX_LINKS_INTERNAL]{};
    uint8_t mLinkCount = 0;

    // Routing + ports
    NcpRouteTable mRoutes{};
    NcpPorts mPorts{};

    // Health counters
    NcpHealth mHealth{};

    // Scratch buffers (no dynamic allocation)
    // Size is chosen conservatively; must be >= CFG.LIMITS.MAX_PACKET_BYTES.
    uint8_t mRxBuf[512]{};
    uint8_t mTxBuf[512]{};
};

} // namespace ncp
