# Navika Communication Protocol (NCP)

NCP is a small, deterministic network + transport layer library for CubeSat onboard communication.
It provides:
- Node addressing (8-bit Node IDs)
- Port-based service demultiplexing
- Static routing table
- End-to-end packet CRC
- Policy hooks (private node protection, broadcast allowlist, etc.)
- Link abstraction (CAN / UART-framed / RS485 / RF gateways) via a simple read/write frame interface
- Health counters for FDIR and debugging

The core is platform-agnostic C++17. Platform adapters (e.g., Linux SocketCAN, STM32 HAL CAN/FDCAN) live under `platform/` and are built as separate targets to keep HAL/OS dependencies out of the core.

#Meaning Of Various Terms:-
- Node ID identifies an NCP device on the network. It’s set in NcpConfig.LOCAL_NODE.
- Link is the physical or transport connection, such as CAN, UART, or a custom radio driver. The core only needs callbacks to read and write frames; it doesn’t require Linux or STM32. You can write a small adapter for your hardware.
- Route tells a node which link to use for a destination node ID. For a simple two-device setup on one link, each node needs a route to the other node using its local link ID.
- Port identifies a service on a node, such as telemetry or commands. The receiver registers a callback for the destination port. The sender puts that port in the packet; it doesn’t register the remote port locally.


-For the NCP Endpoint ON_PACKET can be any function of the same func ptr type that we define

---

## STM32 FDCAN helper functions

The helpers in `platform/stm32/can/ncp_link_can_stm32.hpp` wrap the STM32
FDCAN adapter. The consuming firmware supplies the HAL, an initialized FDCAN
handle, and all node, link, port and payload settings. The adapter uses 64-byte
CAN FD frames; CubeMX must configure FD mode, FIFO 0, and at least
`FILTER_INDEX + 1` standard filter slots. `CAN_ID` selects the standard ID
used for transmit and receive.

### STM32G431xB setup

The STM32G431xB has one FDCAN controller, FDCAN1, and supports CAN FD
(datasheet DS12589, section 3.33). The adapter already uses the STM32G4 HAL by
default; the application must supply the CubeG4 HAL and CMSIS headers and
compile/link the Cube-generated HAL and board initialization code. Do not use
the H7 HAL header in this repository for a G431 build.

In CubeMX, select the actual G431 part and package, enable FDCAN1 and configure:

- Its kernel clock and nominal bit timing to match the other nodes. Select an
  FD-capable frame format. This adapter sends FD frames with bit-rate switching
  disabled, so the data phase uses the nominal bit rate.
- FDCAN1 RX and TX alternate-function pins appropriate to the package and
  board wiring. For example, the datasheet lists PA11 RX and PA12 TX on AF9;
  confirm that the pins are available on the chosen package and board.
- At least one standard filter (`StdFiltersNbr >= 1` with the default filter
  index). The adapter configures that filter, rejects unmatched and remote
  frames globally, and starts the peripheral; call it after `MX_FDCAN1_Init()`
  and before starting FDCAN yourself. It polls RX FIFO 0 and does not require
  FDCAN interrupts. Other code sharing the peripheral must account for these
  filter and start/stop settings.
- A CAN FD-capable external transceiver and correctly terminated CAN bus. The
  MCU's TX/RX pins cannot connect directly to CANH/CANL.

The G4 HAL uses a fixed message RAM layout with 64-byte FIFO elements, so its
initialization structure has no H7-style FIFO element-size settings. NCP still
transmits and expects 64-byte frames. If using the H7 adapter instead, configure
at least one RX FIFO 0 element and one TX FIFO/queue element, each with a data
field of 64 bytes; the adapter checks those settings at initialization.
Both peers must use matching nominal bit timing and the same NCP CAN ID.
All peers on the link must use compatible 64-byte CAN FD framing and updated
NCP fragmentation: the new 64-byte link carries up to 49 payload bytes per
fragment, instead of the former 16-byte limit. Update all peers together; older
32-byte STM32 builds cannot exchange frames with this adapter. Links with an
MTU of 32 bytes or less retain their previous fragmentation sizing.

For a CMake firmware integration, enable `NCP_PLATFORM_STM32`, select
`NCP_STM32_HAL_FAMILY=G4` (the default), set `NCP_STM32_HAL_INCLUDE_DIRS` to
the CubeG4 HAL, CMSIS device, CMSIS core, and application configuration include
directories, and link `ncp_platform_stm32_can` with the firmware's HAL and
startup code. Set the usual STM32 device and HAL module definitions in the
firmware build. For H7, select `NCP_STM32_HAL_FAMILY=H7` instead.

For example, after the firmware initializes FDCAN:

```cpp
#include "ncp_link_can_stm32.hpp"

extern FDCAN_HandleTypeDef hfdcan1;
static ncp::Ncp node;
static ncp::NcpStm32CanCtx canCtx;

ncp::Status OnPacket(void* context, const ncp::NcpDecoded& packet) {
    // Process packet.payload or copy it into application-owned storage.
    (void)context;
    (void)packet;
    return ncp::Status::OK;
}

ncp::Status Setup() {
    ncp::NcpConfig config{};
    config.LOCAL_NODE = 1;
    config.SYSTEM_BUS_LINK = 1;
    ncp::NcpStm32CanConfig canConfig{};
    canConfig.LINK_ID = 1;
    canConfig.CAN_ID = 0x321;
    ncp::Status status = ncp::InitNcp(node, canCtx, config, nullptr, hfdcan1, canConfig);
    if (status != ncp::Status::OK) return status;
    return ncp::RegisterReceiver(node, nullptr, OnPacket, 20);
}

ncp::Status SendExample(const uint8_t* data, size_t length) {
    ncp::NcpSendSpec spec{};
    spec.SRC_NODE = 1;
    spec.SRC_PORT = 10;
    spec.DST_NODE = 2;
    spec.DST_PORT = 20;
    return ncp::SendMessage(node, spec, 1, {data, length});
}
```

`InitNcp` initializes a node if necessary and attaches the configured link. If
called on an already initialized node, it retains that node's original config
and topology and only attaches the additional link. The node, CAN context,
FDCAN handle, and any topology data must stay alive while the link is used.
If initialization or attachment fails, check the returned status before using
the link. `RegisterReceiver` takes a destination port, callback and optional
application context; the context must remain valid until the port is unregistered.
If registration fails after initialization, the link remains attached and must
be closed and the node reinitialized before reusing that link context.

`SendMessage` configures the unicast route and sends the supplied `NcpSendSpec`
and payload. It also has an overload accepting source/destination node and port
arguments directly. For broadcast the helper uses the node's configured system
bus link. A successful send means the local link accepted the frame; it does not
confirm that the receiver processed it. With `ACK_REQUESTED` on a unicast
message, the receiver attempts a receipt ACK after successful reassembly (or
decoding for an unfragmented message), before invoking the endpoint. An ACK is
an empty NCP control packet with source/destination nodes and ports swapped and
the original sequence number, sent on the incoming link. Broadcasts are not
ACKed. `ACK_TX_OK`, `ACK_TX_FAIL` and `ACK_RX` health counters report ACK
activity; TX success means the link accepted the ACK. The sender does not yet
match ACKs to sends, wait for them, send NACKs, or retry. An ACK therefore does
not confirm endpoint execution or provide reliable delivery.

The sender must call `PollOnce()` or `PollMany()` to receive ACKs. A valid ACK
increments `ACK_RX`, but that counter only shows that an ACK arrived; it does
not identify which send it acknowledges. `Send()` returns when the local link
accepts the outgoing frames, without waiting for the receiver. Tracking each
message, matching its ACK, and handling a missing ACK are still needed for
reliable delivery.

Call `node.PollOnce()` or `node.PollMany()` regularly in the receiver's main
loop. The endpoint executes synchronously during polling and its payload is a
non-owning view valid only during the callback. Copy any data needed later.
The NCP instance is not thread-safe; serialize access if used from multiple
execution contexts. Stop using the node before closing its link with
`NcpStm32CanClose`; the node retains the link reference until reinitialized.

## Repository layout

- `include/`  
  Public headers for core NCP + stable link APIs (`include/links/...`)

- `src/`  
  Core implementation (no OS/HAL includes)

- `platform/`  
  Platform-specific link adapters (Linux, STM32, etc.)

- `tests/`  
  Unit tests (pure, no kernel modules required)

- `examples/`  
  Small runnable programs for platform bring-up (e.g., SocketCAN demo)





---

## Build options (CMake)

NCP exposes only three build options:

- `NCP_BUILD_TESTS` (default: ON)  
  Build unit tests.

- `NCP_PLATFORM_LINUX` (default: OFF)  
  Build Linux platform adapters (e.g., SocketCAN).

- `NCP_PLATFORM_STM32` (default: OFF)  
  Build the STM32 HAL FDCAN adapter and examples.

### Example: build core + tests only
```bash
cmake -S . -B build
cmake --build build -j
```
### Example: build Linux SocketCAN adapter + examples
```bash
cmake -S . -B build -DNCP_PLATFORM_LINUX=ON -DNCP_BUILD_TESTS=OFF
cmake --build build -j
```
---

