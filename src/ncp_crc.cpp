#include "ncp_crc.hpp"

namespace ncp {

// CRC-16/CCITT-FALSE (poly 0x1021, init 0xFFFF, xorout 0x0000)
uint16_t NcpCrc16(const uint8_t* data, size_t len, uint16_t seed) {
    uint16_t crc = seed;
    for (size_t i = 0; i < len; ++i) {
        crc ^= static_cast<uint16_t>(data[i]) << 8;
        for (int b = 0; b < 8; ++b) {
            if (crc & 0x8000) crc = static_cast<uint16_t>((crc << 1) ^ NCP_CRC16_POLY);
            else              crc = static_cast<uint16_t>(crc << 1);
        }
    }
    return crc;
}

} // namespace ncp
