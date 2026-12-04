/*
This is made for 

STM32H7A3VIT6

Primarily because it can support FD-CAN and is in inventory

*/


#include "ncp_link_can_stm32.hpp"

#include <cstring>

namespace ncp {
namespace {

NcpLinkInfo CB_Info(void* ctx) {
    return static_cast<NcpStm32CanCtx*>(ctx)->INFO;
}

Status CB_TryWrite(void* ctx, const uint8_t* data, uint16_t len) {
    auto* can = static_cast<NcpStm32CanCtx*>(ctx);
    if (!can->HANDLE || !can->STARTED_HERE || (!data && len > 0)) return Status::BAD_ARG;
    if (len > NCP_STM32_CANFD_FRAME_BYTES) return Status::TOO_LARGE;
    const uint32_t start = HAL_GetTick();
    while (HAL_FDCAN_GetTxFifoFreeLevel(can->HANDLE) == 0) {
        if ((HAL_GetTick() - start) >= can->CFG.TX_WAIT_TIMEOUT_MS) return Status::BUSY;
    }

    // CAN-FD supports a 32-byte data field. Pad shorter encoded NCP packets
    // with zeros; the NCP decoder checks the packet CRC and ignores zero pad.
    uint8_t frameData[NCP_STM32_CANFD_FRAME_BYTES]{};
    if (len > 0) std::memcpy(frameData, data, len);

    FDCAN_TxHeaderTypeDef header{};
    header.Identifier = can->CFG.CAN_ID;
    header.IdType = FDCAN_STANDARD_ID;
    header.TxFrameType = FDCAN_DATA_FRAME;
    header.DataLength = FDCAN_DLC_BYTES_32;
    header.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
    header.BitRateSwitch = FDCAN_BRS_OFF;
    header.FDFormat = FDCAN_FD_CAN;
    header.TxEventFifoControl = FDCAN_NO_TX_EVENTS;
    header.MessageMarker = 0;

    const HAL_StatusTypeDef result = HAL_FDCAN_AddMessageToTxFifoQ(can->HANDLE, &header, frameData);
    if (result == HAL_OK) return Status::OK;
    if (result == HAL_BUSY) return Status::BUSY;
    return Status::IO_FAIL;
}

Status CB_TryRead(void* ctx, NcpRxFrame& out) {
    auto* can = static_cast<NcpStm32CanCtx*>(ctx);
    if (!can->HANDLE || !can->STARTED_HERE || !out.DATA || out.CAPACITY == 0)
        return Status::BAD_ARG;
    if (HAL_FDCAN_GetRxFifoFillLevel(can->HANDLE, FDCAN_RX_FIFO0) == 0)
        return Status::NO_DATA;

    FDCAN_RxHeaderTypeDef header{};
    uint8_t frameData[64]{};
    const HAL_StatusTypeDef result =
        HAL_FDCAN_GetRxMessage(can->HANDLE, FDCAN_RX_FIFO0, &header, frameData);
    if (result != HAL_OK) return (result == HAL_BUSY) ? Status::NO_DATA : Status::IO_FAIL;

    if (header.IdType != FDCAN_STANDARD_ID || header.Identifier != can->CFG.CAN_ID)
        return Status::NO_DATA;
    if (header.RxFrameType != FDCAN_DATA_FRAME || header.FDFormat != FDCAN_FD_CAN)
        return Status::NO_DATA;
    if (header.DataLength != FDCAN_DLC_BYTES_32) return Status::PARSE_FAIL;
    if (out.CAPACITY < NCP_STM32_CANFD_FRAME_BYTES) return Status::TOO_LARGE;

    std::memcpy(out.DATA, frameData, NCP_STM32_CANFD_FRAME_BYTES);
    out.LEN = NCP_STM32_CANFD_FRAME_BYTES;
    return Status::OK;
}

} // namespace

Status NcpStm32CanInit(NcpStm32CanCtx& ctx, FDCAN_HandleTypeDef& handle,
                       const NcpStm32CanConfig& cfg) {
    ctx = NcpStm32CanCtx{};
    if (cfg.MTU_BYTES != NCP_STM32_CANFD_FRAME_BYTES || cfg.CAN_ID > 0x7FFu)
        return Status::BAD_ARG;
    const bool fdEnabled = handle.Init.FrameFormat == FDCAN_FRAME_FD_NO_BRS ||
                           handle.Init.FrameFormat == FDCAN_FRAME_FD_BRS;
    if (!fdEnabled || cfg.FILTER_INDEX >= handle.Init.StdFiltersNbr)
        return Status::BAD_ARG;

    ctx.HANDLE = &handle;
    ctx.CFG = cfg;

    // Use a standard-ID mask filter for the configured NCP CAN identifier.
    FDCAN_FilterTypeDef filter{};
    filter.IdType = FDCAN_STANDARD_ID;
    filter.FilterIndex = cfg.FILTER_INDEX;
    filter.FilterType = FDCAN_FILTER_MASK;
    filter.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
    filter.FilterID1 = cfg.CAN_ID;
    filter.FilterID2 = 0x7FFu;
    if (HAL_FDCAN_ConfigFilter(&handle, &filter) != HAL_OK) {
        ctx = NcpStm32CanCtx{};
        return Status::IO_FAIL;
    }
    if (HAL_FDCAN_ConfigGlobalFilter(&handle, FDCAN_REJECT, FDCAN_REJECT,
                                     FDCAN_REJECT_REMOTE, FDCAN_REJECT_REMOTE) != HAL_OK) {
        ctx = NcpStm32CanCtx{};
        return Status::IO_FAIL;
    }

    // The application must initialize FDCAN and configure its clocks, pins,
    // bit timing, and FD frame format before this adapter is initialized.
    if (HAL_FDCAN_Start(&handle) != HAL_OK) {
        ctx = NcpStm32CanCtx{};
        return Status::IO_FAIL;
    }

    ctx.STARTED_HERE = true;
    ctx.INFO.LINK_ID = cfg.LINK_ID;
    ctx.INFO.MTU_BYTES = NCP_STM32_CANFD_FRAME_BYTES;
    ctx.INFO.FRAG_ALLOWED = true;
    return Status::OK;
}

void NcpStm32CanClose(NcpStm32CanCtx& ctx) {
    if (ctx.HANDLE && ctx.STARTED_HERE) (void)HAL_FDCAN_Stop(ctx.HANDLE);
    ctx = NcpStm32CanCtx{};
}

NcpLink NcpMakeStm32CanLink(NcpStm32CanCtx& ctx) {
    NcpLink link{};
    link.CTX = &ctx;
    link.INFO = &CB_Info;
    link.TRY_READ = &CB_TryRead;
    link.TRY_WRITE = &CB_TryWrite;
    return link;
}


#include <cstdio>
#include <cstring>

#include "ncp.hpp"
#include "ncp_link_can_stm32.hpp"


 
 

// //The code below is to initialize the CAN-FD of the device
// static Status InitNcp(Ncp& ncp,NcpStm32CanCtx& canCtx,uint8_t localNode,FDCAN_HandleTypeDef hfdcan1)
// {
//     NcpConfig cfg{};
//     cfg.LOCAL_NODE = localNode;
//     cfg.SYSTEM_BUS_LINK = 1;

//     Status status = ncp.Init(cfg);
//     if (status != Status::OK) return status;

//     NcpStm32CanConfig canCfg{};
//     canCfg.LINK_ID = 1;
//     canCfg.CAN_ID = 0x321;

//     status = NcpStm32CanInit(canCtx, hfdcan1, canCfg);
//     if (status != Status::OK) return status;

//     return ncp.AddLink(NcpMakeStm32CanLink(canCtx));
// }


// /*
//     The code given below is to send 
//     message
// */

// static Status SendMessage(const uint8_t* msg,
//     size_t msg_size, 
//     NodeId SRC_NODE,PortID SRC_PORT,
//     NodeId DST_NODE,PortId DST_PORT,
//     InterfaceId outer_linker)
// {

//     /*
//     SetRoute(DST NODE and LINK) 
//     and checks whether there can be a route

//     VIMP(For current iteration there is no
//     forwarding implemented so there must exist
//     a connection between 2 nodes directly
//     to send data
//     */
//     if (ncp.SetRoute(DST_NODE,outer_linker) != Status::OK) {
//         printf("Could not set route\n");
//         return;
//     }

//     //Make sure that  message is of  type uint8_t any time you are sending
//     //data
//     NcpSendSpec spec{};
//     spec.SRC_NODE = SRC_NODE;
//     spec.DST_NODE = DST_NODE;
//     spec.SRC_PORT = SRC_PORT;
//     spec.DST_PORT = DST_PORT;

//     const Status status = ncp.Send(
//         spec,
//         ByteBufConst{
//             message,
//             msg_size
//             //Here We are assuming that if you were about to send 
//             //a string msg_size is -1 sizeof(msg) so that you don't
//             //send '\0'
//         });
//     return status;

//     //printf("Send status: %d\n", static_cast<int>(status));
// }
 
} // namespace ncp
