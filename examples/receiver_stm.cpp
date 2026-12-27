#include <cstdio>

#include "ncp_link_can_stm32.hpp"

// CubeMX provides this handle. Initialize FDCAN before calling ReceiverInit().
extern "C" FDCAN_HandleTypeDef hfdcan1;

namespace {
ncp::Ncp receiver;
ncp::NcpStm32CanCtx canCtx;
constexpr ncp::InterfaceId CAN_LINK = 1;

ncp::Status OnMessage(void*, const ncp::NcpDecoded& packet) {
    std::printf("Received from node 0x%02X: ", packet.hdr.SRC_NODE);
    for (size_t i = 0; i < packet.payload.SIZE; ++i)
        std::putchar(static_cast<char>(packet.payload.DATA[i]));
    std::putchar('\n');
    // The payload view is only valid during this callback; copy it to retain it.
    return ncp::Status::OK;
}
}

// Example: configure node 2 and register the callback for destination port 20.
ncp::Status ReceiverInit() {
    ncp::NcpConfig nodeConfig{};
    nodeConfig.LOCAL_NODE = 2;
    nodeConfig.SYSTEM_BUS_LINK = CAN_LINK;

    ncp::NcpStm32CanConfig canConfig{};
    canConfig.LINK_ID = CAN_LINK;
    canConfig.CAN_ID = 0x321; // Must match the sender's CAN ID.
    // CubeMX must allocate at least FILTER_INDEX + 1 standard filters.

    ncp::Status status = ncp::InitNcp(receiver, canCtx, nodeConfig, nullptr, hfdcan1, canConfig);
    if (status != ncp::Status::OK) return status;
    return ncp::RegisterReceiver(receiver, nullptr, &OnMessage, 20);
}

// Call regularly from the main loop; OnMessage executes during polling.
ncp::Status PollReceiver() {
    return receiver.PollOnce();
}
