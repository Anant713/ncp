    #include "ncp_link_can_stm32.hpp"

// CubeMX provides this handle. Initialize FDCAN before calling SenderInit().
extern "C" FDCAN_HandleTypeDef hfdcan1;

namespace {
ncp::Ncp sender;
ncp::NcpStm32CanCtx canCtx;
constexpr ncp::NodeId LOCAL_NODE = 1;
constexpr ncp::InterfaceId CAN_LINK = 1;
}

// Example: configure node 1 and attach its FDCAN link.
ncp::Status SenderInit() {
    ncp::NcpConfig nodeConfig{};
    nodeConfig.LOCAL_NODE = LOCAL_NODE;
    nodeConfig.SYSTEM_BUS_LINK = CAN_LINK;

    ncp::NcpStm32CanConfig canConfig{};
    canConfig.LINK_ID = CAN_LINK;
    canConfig.CAN_ID = 0x321;
    // CubeMX must allocate at least FILTER_INDEX + 1 standard filters.

    return ncp::InitNcp(sender, canCtx, nodeConfig, nullptr, hfdcan1, canConfig);
}

// Example: send text from node 1, port 10, to node 2, port 20.
ncp::Status SenderSendExample() {
    static const char message[] = "HI HELLO HOW ARE YOU DOING 123";
    ncp::NcpSendSpec spec{};
    spec.SRC_NODE = LOCAL_NODE;
    spec.SRC_PORT = 10;
    spec.DST_NODE = 2;
    spec.DST_PORT = 20;
    spec.ACK_REQUESTED = false;

    const ncp::ByteBufConst payload{
        reinterpret_cast<const uint8_t*>(message), sizeof(message) - 1
    };
    // SendMessage configures the unicast route through CAN_LINK, then sends.
    return ncp::SendMessage(sender, spec, CAN_LINK, payload);
}
