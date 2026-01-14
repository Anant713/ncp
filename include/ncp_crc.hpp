// include/ncp_crc.hpp
#pragma once
#include <cstdint>
#include <cstddef>

namespace ncp {

// CRC-16/CCITT-FALSE (common, simple, embedded-friendly).
// Polynomial: 0x1021
// Init:       0xFFFF
// XorOut:     0x0000
//
// Used for:
// - End-to-end packet CRC in ncp_packet (header+payload)
// - (Later) stream framing CRC if you want
//
static constexpr uint16_t NCP_CRC16_INIT = 0xFFFF;
static constexpr uint16_t NCP_CRC16_POLY = 0x1021;

uint16_t NcpCrc16(const uint8_t* data, size_t len, uint16_t seed = NCP_CRC16_INIT);

} // namespace ncp
