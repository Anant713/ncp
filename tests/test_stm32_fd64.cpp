#include <cassert>
#include <cstring>
#include <initializer_list>
#include "ncp_link_can_stm32.hpp"

using namespace ncp;

// Host transport to test framing, not a simulation of the three-entry MCU FIFO.
static uint8_t frames[16][64]{};
static unsigned written = 0, readIndex = 0, delivered = 0;
static size_t expectedSize = 0;
static uint8_t payload[497]{};

uint32_t HAL_GetTick() { return 0; }
uint32_t HAL_FDCAN_GetTxFifoFreeLevel(FDCAN_HandleTypeDef*) { return 1; }
HAL_StatusTypeDef HAL_FDCAN_AddMessageToTxFifoQ(FDCAN_HandleTypeDef*, FDCAN_TxHeaderTypeDef* h, uint8_t* data) {
    assert(written < 16 && h->DataLength == FDCAN_DLC_BYTES_64);
    std::memcpy(frames[written++], data, 64);
    return HAL_OK;
}
uint32_t HAL_FDCAN_GetRxFifoFillLevel(FDCAN_HandleTypeDef*, uint32_t) { return written - readIndex; }
HAL_StatusTypeDef HAL_FDCAN_GetRxMessage(FDCAN_HandleTypeDef*, uint32_t, FDCAN_RxHeaderTypeDef* h, uint8_t* data) {
    h->IdType = FDCAN_STANDARD_ID; h->Identifier = 0x321;
    h->RxFrameType = FDCAN_DATA_FRAME; h->FDFormat = FDCAN_FD_CAN;
    h->DataLength = FDCAN_DLC_BYTES_64;
    std::memcpy(data, frames[readIndex++], 64);
    return HAL_OK;
}
HAL_StatusTypeDef HAL_FDCAN_ConfigFilter(FDCAN_HandleTypeDef*, FDCAN_FilterTypeDef*) { return HAL_OK; }
HAL_StatusTypeDef HAL_FDCAN_ConfigGlobalFilter(FDCAN_HandleTypeDef*, uint32_t, uint32_t, uint32_t, uint32_t) { return HAL_OK; }
HAL_StatusTypeDef HAL_FDCAN_Start(FDCAN_HandleTypeDef*) { return HAL_OK; }
HAL_StatusTypeDef HAL_FDCAN_Stop(FDCAN_HandleTypeDef*) { return HAL_OK; }

static Status Receive(void*, const NcpDecoded& packet) {
    assert(packet.payload.SIZE == expectedSize);
    assert(std::memcmp(packet.payload.DATA, payload, expectedSize) == 0);
    ++delivered;
    return Status::OK;
}

int main() {
    for (size_t i = 0; i < sizeof(payload); ++i) payload[i] = static_cast<uint8_t>(i);
    FDCAN_HandleTypeDef txHandle{}, rxHandle{};
    txHandle.Init.FrameFormat = rxHandle.Init.FrameFormat = FDCAN_FRAME_FD_NO_BRS;
    txHandle.Init.StdFiltersNbr = rxHandle.Init.StdFiltersNbr = 1;
    NcpConfig txConfig{}, rxConfig{};
    txConfig.LOCAL_NODE = 1; rxConfig.LOCAL_NODE = 2;
    txConfig.LIMITS.MAX_PACKET_BYTES = rxConfig.LIMITS.MAX_PACKET_BYTES = 512;
    txConfig.LIMITS.MAX_PAYLOAD_BYTES = rxConfig.LIMITS.MAX_PAYLOAD_BYTES = 497;
    Ncp tx, rx;
    NcpStm32CanCtx txCtx{}, rxCtx{};
    NcpStm32CanConfig canConfig{};
    assert(InitNcp(tx, txCtx, txConfig, nullptr, txHandle, canConfig) == Status::OK);
    assert(InitNcp(rx, rxCtx, rxConfig, nullptr, rxHandle, canConfig) == Status::OK);
    assert(RegisterReceiver(rx, nullptr, Receive, 20) == Status::OK);
    assert(tx.SetRoute(2, canConfig.LINK_ID) == Status::OK);
    NcpSendSpec spec{};
    spec.SRC_NODE = 1; spec.DST_NODE = 2; spec.SRC_PORT = 10; spec.DST_PORT = 20;

    for (size_t size : {size_t{49}, size_t{50}, size_t{98}, size_t{200}, size_t{497}}) {
        written = readIndex = 0;
        expectedSize = size;
        const unsigned before = delivered;
        assert(tx.Send(spec, {payload, size}) == Status::OK);
        const size_t expectedFrames = size <= 49 ? 1 : (size + 48) / 49;
        assert(written == expectedFrames);
        for (unsigned i = 0; i < written; ++i) {
            NcpDecoded packet{};
            assert(NcpDecode({frames[i], 64}, packet) == Status::OK);
            assert(packet.payload.SIZE == (i + 1 < written ? 49 : size - 49 * i));
            assert(rx.PollOnce() == Status::OK);
            assert(delivered == before + (i + 1 == written ? 1u : 0u));
        }
    }
    NcpStm32CanClose(txCtx);
    NcpStm32CanClose(rxCtx);
}
