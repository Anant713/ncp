#pragma once
#include <cstdint>
struct FDCAN_InitTypeDef {
    uint32_t FrameFormat = 0; uint32_t StdFiltersNbr = 0;
#ifdef NCP_STM32_HAL_H7
    uint32_t RxFifo0ElmtsNbr = 0, RxFifo0ElmtSize = 0;
    uint32_t TxFifoQueueElmtsNbr = 0, TxElmtSize = 0;
#endif
};
struct FDCAN_HandleTypeDef { FDCAN_InitTypeDef Init{}; };
struct FDCAN_FilterTypeDef { uint32_t IdType, FilterIndex, FilterType, FilterConfig, FilterID1, FilterID2; };
struct FDCAN_TxHeaderTypeDef { uint32_t Identifier, IdType, TxFrameType, DataLength, ErrorStateIndicator, BitRateSwitch, FDFormat, TxEventFifoControl, MessageMarker; };
struct FDCAN_RxHeaderTypeDef { uint32_t Identifier, IdType, RxFrameType, DataLength, FDFormat; };
enum HAL_StatusTypeDef { HAL_OK, HAL_ERROR, HAL_BUSY };
#define FDCAN_STANDARD_ID 0u
#define FDCAN_EXTENDED_ID 1u
#define FDCAN_ACCEPT_IN_RX_FIFO0 0u
#define FDCAN_DATA_FRAME 0u
#define FDCAN_DLC_BYTES_32 13u
#define FDCAN_DLC_BYTES_64 15u
#define FDCAN_DATA_BYTES_24 8u
#define FDCAN_DATA_BYTES_32 10u
#define FDCAN_DATA_BYTES_48 14u
#define FDCAN_DATA_BYTES_64 18u
#define FDCAN_ESI_ACTIVE 0u
#define FDCAN_BRS_OFF 0u
#define FDCAN_FD_CAN 1u
#define FDCAN_NO_TX_EVENTS 0u
#define FDCAN_RX_FIFO0 0u
#define FDCAN_FRAME_FD_NO_BRS 1u
#define FDCAN_FRAME_FD_BRS 2u
#define FDCAN_FILTER_MASK 2u
#define FDCAN_FILTER_TO_RXFIFO0 1u
#define FDCAN_REJECT 2u
#define FDCAN_REJECT_REMOTE 1u
#define FDCAN_IT_RX_FIFO0_NEW_MESSAGE 1u
uint32_t HAL_GetTick();
uint32_t HAL_FDCAN_GetTxFifoFreeLevel(FDCAN_HandleTypeDef*);
HAL_StatusTypeDef HAL_FDCAN_AddMessageToTxFifoQ(FDCAN_HandleTypeDef*, FDCAN_TxHeaderTypeDef*, uint8_t*);
uint32_t HAL_FDCAN_GetRxFifoFillLevel(FDCAN_HandleTypeDef*, uint32_t);
HAL_StatusTypeDef HAL_FDCAN_GetRxMessage(FDCAN_HandleTypeDef*, uint32_t, FDCAN_RxHeaderTypeDef*, uint8_t*);
HAL_StatusTypeDef HAL_FDCAN_ConfigFilter(FDCAN_HandleTypeDef*, FDCAN_FilterTypeDef*);
HAL_StatusTypeDef HAL_FDCAN_ConfigGlobalFilter(FDCAN_HandleTypeDef*, uint32_t, uint32_t, uint32_t, uint32_t);
HAL_StatusTypeDef HAL_FDCAN_Start(FDCAN_HandleTypeDef*);
HAL_StatusTypeDef HAL_FDCAN_Stop(FDCAN_HandleTypeDef*);
HAL_StatusTypeDef HAL_FDCAN_ActivateNotification(FDCAN_HandleTypeDef*, uint32_t, uint32_t);
HAL_StatusTypeDef HAL_FDCAN_DeactivateNotification(FDCAN_HandleTypeDef*, uint32_t);
