#pragma once

// Select the family HAL through NCP_STM32_HAL_H7. G4 is the default.
#if defined(NCP_STM32_HAL_H7)
#include "stm32h7xx_hal.h"
#else
#include "stm32g4xx_hal.h"
#endif
#include "ncp_link.hpp"

namespace ncp {


//Change this if needed(BUT REMEMBER YOU'll ALSO NEED TO CHANAGE 
// FRAGMENTATION BS)
static constexpr uint16_t NCP_STM32_CANFD_FRAME_BYTES = 32;

struct NcpStm32CanConfig {
    InterfaceId LINK_ID = 1;
    uint16_t MTU_BYTES = NCP_STM32_CANFD_FRAME_BYTES;
    uint32_t CAN_ID = 0x321; // 11-bit standard CAN identifier
    uint32_t FILTER_INDEX = 0;
    uint32_t TX_WAIT_TIMEOUT_MS = 100;
};

// The FDCAN handle is created and clock/pin configured by the application
// (typically CubeMX); configure FD-capable mode and at least FILTER_INDEX + 1
// standard filters. The context and handle must outlive the NcpLink.
struct NcpStm32CanCtx {
    FDCAN_HandleTypeDef* HANDLE = nullptr;
    NcpStm32CanConfig CFG{};
    NcpLinkInfo INFO{};
    bool STARTED_HERE = false;
};

Status NcpStm32CanInit(NcpStm32CanCtx& CTX, FDCAN_HandleTypeDef& HANDLE,
                       const NcpStm32CanConfig& CFG = {});
void NcpStm32CanClose(NcpStm32CanCtx& CTX);
NcpLink NcpMakeStm32CanLink(NcpStm32CanCtx& CTX);

} // namespace ncp
