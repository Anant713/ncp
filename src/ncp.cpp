#include "ncp.hpp"

namespace ncp {

Ncp::Ncp() {}

Status Ncp::Init(const NcpConfig& CFG, const NcpTopology* TOPO) {
    mCfg = CFG;
    mTopo = TOPO;
    mLinkCount = 0;
    mRoutes.Clear();
    mPorts.Clear();
    mHealth.Clear();

    if (mCfg.LOCAL_NODE == NCP_NODE_INVALID) return Status::BAD_ARG;

    // Hard safety: scratch buffers must fit configured max packet size
    if (mCfg.LIMITS.MAX_PACKET_BYTES > sizeof(mRxBuf) ||
        mCfg.LIMITS.MAX_PACKET_BYTES > sizeof(mTxBuf)) {
        return Status::BAD_ARG;
    }

    mInit = true;
    return Status::OK;
}

Status Ncp::AddLink(const NcpLink& LINK) {
    if (!mInit) return Status::NOT_INIT;
    if (!LINK.INFO || !LINK.TRY_READ || !LINK.TRY_WRITE) return Status::BAD_ARG;

    if (mLinkCount >= NCP_MAX_LINKS_INTERNAL) return Status::TOO_LARGE;
    if (mLinkCount >= mCfg.LIMITS.MAX_LINKS) return Status::TOO_LARGE;

    // Prevent duplicate LINK_ID
    const NcpLinkInfo inf = NcpLinkGetInfo(LINK);
    for (uint8_t i = 0; i < mLinkCount; ++i) {
        if (NcpLinkGetInfo(mLinks[i]).LINK_ID == inf.LINK_ID) return Status::BAD_ARG;
    }

    mLinks[mLinkCount++] = LINK;
    return Status::OK;
}

Status Ncp::SetRoute(NodeId DST_NODE, InterfaceId OUT_LINK) {
    if (!mInit) return Status::NOT_INIT;
    return mRoutes.SetRoute(DST_NODE, OUT_LINK);
}

Status Ncp::RegisterPort(PortId PORT, const NcpEndpoint& EP) {
    if (!mInit) return Status::NOT_INIT;
    return mPorts.Register(PORT, EP);
}

Status Ncp::UnregisterPort(PortId PORT) {
    if (!mInit) return Status::NOT_INIT;
    return mPorts.Unregister(PORT);
}

int Ncp::FindLinkIndex(InterfaceId LINK_ID) const {
    for (uint8_t i = 0; i < mLinkCount; ++i) {
        if (NcpLinkGetInfo(mLinks[i]).LINK_ID == LINK_ID) return static_cast<int>(i);
    }
    return -1;
}

bool Ncp::IsTxAllowed(const NcpHeader& HDR, InterfaceId /*OUT_LINK*/) const {
    // Block invalid nodes
    if (HDR.SRC_NODE == NCP_NODE_INVALID || HDR.DST_NODE == NCP_NODE_INVALID) return false;

    // Broadcast only for explicitly allowed ports
    if (HDR.DST_NODE == NCP_NODE_BROADCAST) {
        return NcpBcastAllowed(mTopo, HDR.DST_PORT);
    }

    // Private node protection: only owner can address private node
    if (NcpIsPrivate(mTopo, HDR.DST_NODE)) {
        const NodeId owner = NcpOwnerOf(mTopo, HDR.DST_NODE);
        return (owner != NCP_NODE_INVALID) && (HDR.SRC_NODE == owner);
    }

    return true;
}

bool Ncp::IsRxAllowed(const NcpHeader& HDR, InterfaceId IN_LINK) const {
    // Drop invalid node ids
    if (HDR.SRC_NODE == NCP_NODE_INVALID || HDR.DST_NODE == NCP_NODE_INVALID) return false;

    // Broadcast must be port-allowed
    if (HDR.DST_NODE == NCP_NODE_BROADCAST) {
        return NcpBcastAllowed(mTopo, HDR.DST_PORT);
    }

    // Private node containment: never allow private-dest packets to appear on system bus
    if (IN_LINK == mCfg.SYSTEM_BUS_LINK && NcpIsPrivate(mTopo, HDR.DST_NODE)) {
        return false;
    }

    return true;
}

Status Ncp::DeliverLocal(const NcpDecoded& PKT) {
    NcpEndpoint ep{};
    if (!mPorts.Find(PKT.hdr.DST_PORT, ep)) {
        mHealth.DROP_PORT_UNREG++;
        return Status::PORT_UNREG;
    }
    if (!ep.ON_PACKET) {
        mHealth.DROP_PORT_UNREG++;
        return Status::PORT_UNREG;
    }
    return ep.ON_PACKET(ep.CTX, PKT);
}

Status Ncp::Forward(ByteBufConst /*ENCODED*/, const NcpHeader& /*HDR*/) {
    // v1 minimal: no forwarding (only local delivery)
    mHealth.DROP_NO_ROUTE++;
    return Status::NO_ROUTE;
}

Status Ncp::Send(const NcpSendSpec& SPEC, ByteBufConst PAYLOAD) {
    if (!mInit) return Status::NOT_INIT;

    NcpHeader hdr{};
    hdr.VERSION = NCP_VERSION;
    hdr.FLAGS = 0;
    if (SPEC.ACK_REQUESTED) hdr.FLAGS |= NCP_FLAG(NcpFlag::ACK_REQUESTED);

    hdr.SRC_NODE = SPEC.SRC_NODE;
    hdr.DST_NODE = SPEC.DST_NODE;
    hdr.SRC_PORT = SPEC.SRC_PORT;
    hdr.DST_PORT = SPEC.DST_PORT;
    hdr.SEQ = 0;

    if (PAYLOAD.SIZE > 0xFFFFu) return Status::TOO_LARGE;
    hdr.PAYLOAD_LEN = static_cast<uint16_t>(PAYLOAD.SIZE);

    // Decide outgoing link
    InterfaceId outLink = 0xFF;

    if (hdr.DST_NODE == NCP_NODE_BROADCAST) {
        outLink = mCfg.SYSTEM_BUS_LINK;
    } else {
        if (!mRoutes.GetRoute(hdr.DST_NODE, outLink)) {
            mHealth.DROP_NO_ROUTE++;
            return Status::NO_ROUTE;
        }
    }

    if (!IsTxAllowed(hdr, outLink)) {
        mHealth.DROP_NOT_ALLOWED++;
        return Status::NOT_ALLOWED;
    }

    const int idx = FindLinkIndex(outLink);
    if (idx < 0) return Status::BAD_ARG;

    size_t encLen = 0;
    Status s = NcpEncode(hdr, PAYLOAD, ByteBuf{mTxBuf, sizeof(mTxBuf)}, encLen);
    if (s != Status::OK) return s;

    const NcpLinkInfo inf = NcpLinkGetInfo(mLinks[idx]);
    if (encLen > inf.MTU_BYTES) return Status::MTU_EXCEEDED;

    s = NcpLinkTryWrite(mLinks[idx], mTxBuf, static_cast<uint16_t>(encLen));
    if (s == Status::OK) mHealth.TX_OK++;
    else mHealth.TX_FAIL++;
    return s;
}

Status Ncp::PollOnce() {
    if (!mInit) return Status::NOT_INIT;

    bool didWork = false;

    for (uint8_t i = 0; i < mLinkCount; ++i) {
        NcpRxFrame fr{};
        fr.DATA = mRxBuf;
        fr.CAPACITY = static_cast<uint16_t>(sizeof(mRxBuf));
        fr.LEN = 0;

        Status rs = NcpLinkTryRead(mLinks[i], fr);
        if (rs == Status::NO_DATA) continue;
        if (rs != Status::OK) {
            mHealth.RX_FAIL++;
            continue;
        }

        didWork = true;

        // Decode
        NcpDecoded pkt{};
        const Status ds = NcpDecode(ByteBufConst{mRxBuf, fr.LEN}, pkt);
        if (ds != Status::OK) {
            if (ds == Status::TOO_SMALL) mHealth.RX_TOO_SMALL++;
            else if (ds == Status::TOO_LARGE) mHealth.RX_TOO_LARGE++;
            else if (ds == Status::CRC_FAIL) mHealth.RX_CRC_FAIL++;
            else if (ds == Status::VERSION_UNSUP) mHealth.RX_VER_FAIL++;
            else mHealth.RX_PARSE_FAIL++;
            continue;
        }

        const InterfaceId inLink = NcpLinkGetInfo(mLinks[i]).LINK_ID;
        if (!IsRxAllowed(pkt.hdr, inLink)) {
            mHealth.DROP_NOT_ALLOWED++;
            continue;
        }

        // Local delivery rules
        if (pkt.hdr.DST_NODE == mCfg.LOCAL_NODE || pkt.hdr.DST_NODE == NCP_NODE_BROADCAST) {
            Status del = DeliverLocal(pkt);
            if (del == Status::OK) mHealth.RX_OK++;
            else if (del == Status::QUEUE_FULL) mHealth.DROP_QUEUE_FULL++;
            // PORT_UNREG counter is incremented in DeliverLocal()
            continue;
        }

        // Not for me → v1 drop (no forwarding)
        (void)Forward(ByteBufConst{mRxBuf, fr.LEN}, pkt.hdr);
    }

    return didWork ? Status::OK : Status::NO_DATA;
}

Status Ncp::PollMany(uint32_t MAX_STEPS) {
    if (!mInit) return Status::NOT_INIT;
    for (uint32_t i = 0; i < MAX_STEPS; ++i) {
        Status s = PollOnce();
        if (s == Status::NO_DATA) return Status::NO_DATA;
        if (s != Status::OK) return s;
    }
    return Status::OK;
}

} // namespace ncp
