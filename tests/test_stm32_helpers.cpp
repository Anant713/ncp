#include <cassert>
#include <cstring>

#include "ncp_link_can_stm32.hpp"

using namespace ncp;

static uint8_t frame[64]{};
static bool hasFrame = false;
static unsigned starts = 0;
static unsigned stops = 0;
static uint32_t filterId = 0;
static unsigned received = 0;
static void* seenContext = nullptr;

uint32_t HAL_GetTick() { return 0; }
uint32_t HAL_FDCAN_GetTxFifoFreeLevel(FDCAN_HandleTypeDef*) { return 1; }
HAL_StatusTypeDef HAL_FDCAN_AddMessageToTxFifoQ(FDCAN_HandleTypeDef*, FDCAN_TxHeaderTypeDef* header, uint8_t* data) {
    assert(header->Identifier == 0x456);
    assert(header->DataLength == FDCAN_DLC_BYTES_64);
    std::memcpy(frame, data, sizeof(frame));
    hasFrame = true;
    return HAL_OK;
}
uint32_t HAL_FDCAN_GetRxFifoFillLevel(FDCAN_HandleTypeDef*, uint32_t) { return hasFrame ? 1 : 0; }
HAL_StatusTypeDef HAL_FDCAN_GetRxMessage(FDCAN_HandleTypeDef*, uint32_t, FDCAN_RxHeaderTypeDef* header, uint8_t* data) {
    header->IdType = FDCAN_STANDARD_ID; header->Identifier = 0x456;
    header->RxFrameType = FDCAN_DATA_FRAME; header->FDFormat = FDCAN_FD_CAN;
    header->DataLength = FDCAN_DLC_BYTES_64;
    std::memcpy(data, frame, sizeof(frame)); hasFrame = false;
    return HAL_OK;
}
HAL_StatusTypeDef HAL_FDCAN_ConfigFilter(FDCAN_HandleTypeDef*, FDCAN_FilterTypeDef* filter) { filterId = filter->FilterID1; return HAL_OK; }
HAL_StatusTypeDef HAL_FDCAN_ConfigGlobalFilter(FDCAN_HandleTypeDef*, uint32_t, uint32_t, uint32_t, uint32_t) { return HAL_OK; }
HAL_StatusTypeDef HAL_FDCAN_Start(FDCAN_HandleTypeDef*) { ++starts; return HAL_OK; }
HAL_StatusTypeDef HAL_FDCAN_Stop(FDCAN_HandleTypeDef*) { ++stops; return HAL_OK; }

static Status OnPacket(void* context, const NcpDecoded& packet) {
    ++received;
    seenContext = context;
    assert(packet.hdr.SRC_NODE == 1 && packet.hdr.DST_NODE == 2);
    assert(packet.hdr.SRC_PORT == 10 && packet.hdr.DST_PORT == 20);
    assert(NCP_HAS_FLAG(packet.hdr.FLAGS, NcpFlag::ACK_REQUESTED));
    assert(packet.payload.SIZE == 3 && std::memcmp(packet.payload.DATA, "abc", 3) == 0);
    return Status::OK;
}

int main() {
    FDCAN_HandleTypeDef txHandle{}, rxHandle{};
    txHandle.Init.FrameFormat = rxHandle.Init.FrameFormat = FDCAN_FRAME_FD_NO_BRS;
    txHandle.Init.StdFiltersNbr = rxHandle.Init.StdFiltersNbr = 1;
#ifdef NCP_STM32_HAL_H7
    txHandle.Init.RxFifo0ElmtsNbr = rxHandle.Init.RxFifo0ElmtsNbr = 1;
    txHandle.Init.TxFifoQueueElmtsNbr = rxHandle.Init.TxFifoQueueElmtsNbr = 1;
    txHandle.Init.RxFifo0ElmtSize = rxHandle.Init.RxFifo0ElmtSize = FDCAN_DATA_BYTES_64;
    txHandle.Init.TxElmtSize = rxHandle.Init.TxElmtSize = FDCAN_DATA_BYTES_64;
    NcpStm32CanCtx invalid{};
    txHandle.Init.TxElmtSize = FDCAN_DATA_BYTES_48;
    assert(NcpStm32CanInit(invalid, txHandle) == Status::BAD_ARG);
    txHandle.Init.TxElmtSize = FDCAN_DATA_BYTES_64;
    txHandle.Init.RxFifo0ElmtSize = FDCAN_DATA_BYTES_48;
    assert(NcpStm32CanInit(invalid, txHandle) == Status::BAD_ARG);
    txHandle.Init.RxFifo0ElmtSize = FDCAN_DATA_BYTES_64;
    txHandle.Init.RxFifo0ElmtsNbr = 0;
    assert(NcpStm32CanInit(invalid, txHandle) == Status::BAD_ARG);
    txHandle.Init.RxFifo0ElmtsNbr = 1;
#endif
    NcpStm32CanConfig canCfg{}; canCfg.CAN_ID = 0x456; canCfg.LINK_ID = 3;
    NcpConfig txCfg{}, rxCfg{}; txCfg.LOCAL_NODE = 1; rxCfg.LOCAL_NODE = 2;
    Ncp tx, rx; NcpStm32CanCtx txCtx{}, rxCtx{};
    assert(InitNcp(tx, txCtx, txCfg, nullptr, txHandle, canCfg) == Status::OK);
    assert(InitNcp(rx, rxCtx, rxCfg, nullptr, rxHandle, canCfg) == Status::OK);
    assert(starts == 2 && filterId == 0x456);
    int applicationContext = 42;
    assert(RegisterReceiver(rx, &applicationContext, OnPacket, 20) == Status::OK);
    assert(RegisterReceiver(rx, &applicationContext, OnPacket, 20) == Status::PORT_IN_USE);
    assert(RegisterReceiver(rx, nullptr, nullptr, 21) == Status::BAD_ARG);
    NcpSendSpec spec{}; spec.SRC_NODE = 1; spec.DST_NODE = 2;
    spec.SRC_PORT = 10; spec.DST_PORT = 20; spec.ACK_REQUESTED = true;
    const uint8_t bytes[] = {'a', 'b', 'c'};
    assert(SendMessage(tx, spec, 3, {bytes, sizeof(bytes)}) == Status::OK);
    assert(rx.PollOnce() == Status::OK);
    assert(received == 1 && seenContext == &applicationContext);
    assert(SendMessage(tx, 1, 10, 2, 20, 3, {bytes, sizeof(bytes)}) == Status::OK);
    NcpDecoded decoded{};
    assert(NcpDecode({frame, sizeof(frame)}, decoded) == Status::OK);
    assert(!NCP_HAS_FLAG(decoded.hdr.FLAGS, NcpFlag::ACK_REQUESTED));
    NcpStm32CanCtx duplicate{};
    assert(InitNcp(tx, duplicate, txCfg, nullptr, txHandle, canCfg) == Status::BAD_ARG);
    assert(stops == 1); // Failed link attachment stops the peripheral it started.
    NcpStm32CanClose(txCtx); NcpStm32CanClose(rxCtx);
    assert(stops == 3);
}
