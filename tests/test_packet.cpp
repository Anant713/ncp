#include <cassert>
#include <cstdint>
#include <cstdio>

#include "ncp_packet.hpp"

using namespace ncp;

static void test_roundtrip() {
    uint8_t payloadBytes[5] = {1, 2, 3, 4, 5};

    NcpHeader hdr{};
    hdr.VERSION = NCP_VERSION;
    hdr.FLAGS = 0;
    hdr.SRC_NODE = 0x01;
    hdr.DST_NODE = 0x02;
    hdr.SRC_PORT = 10;
    hdr.DST_PORT = 20;
    hdr.SEQ = 7;
    hdr.PAYLOAD_LEN = 5;

    uint8_t encBuf[128]{};
    ByteBuf out{encBuf, sizeof(encBuf)};

    size_t encLen = 0;
    Status s = NcpEncode(hdr, ByteBufConst{payloadBytes, 5}, out, encLen);
    assert(s == Status::OK);
    assert(encLen == NCP_ENCODED_BYTES(5));

    NcpDecoded dec{};
    s = NcpDecode(ByteBufConst{encBuf, encLen}, dec);
    assert(s == Status::OK);
    assert(dec.hdr.SRC_NODE == 0x01);
    assert(dec.hdr.DST_NODE == 0x02);
    assert(dec.hdr.SRC_PORT == 10);
    assert(dec.hdr.DST_PORT == 20);
    assert(dec.hdr.SEQ == 7);
    assert(dec.payload.SIZE == 5);

    for (size_t i = 0; i < dec.payload.SIZE; ++i) {
        assert(dec.payload.DATA[i] == payloadBytes[i]);
    }
}

static void test_crc_fail() {
    uint8_t payloadBytes[3] = {9, 8, 7};

    NcpHeader hdr{};
    hdr.VERSION = NCP_VERSION;
    hdr.SRC_NODE = 0x01;
    hdr.DST_NODE = 0x02;
    hdr.SRC_PORT = 1;
    hdr.DST_PORT = 2;
    hdr.SEQ = 1;
    hdr.PAYLOAD_LEN = 3;

    uint8_t encBuf[128]{};
    size_t encLen = 0;
    Status s = NcpEncode(hdr, ByteBufConst{payloadBytes, 3}, ByteBuf{encBuf, sizeof(encBuf)}, encLen);
    assert(s == Status::OK);

    // Corrupt one payload byte
    encBuf[NCP_HEADER_WIRE_BYTES + 1] ^= 0xFF;

    NcpDecoded dec{};
    s = NcpDecode(ByteBufConst{encBuf, encLen}, dec);
    assert(s == Status::CRC_FAIL);
}

static void test_version_fail() {
    uint8_t payloadBytes[1] = {42};

    NcpHeader hdr{};
    hdr.VERSION = NCP_VERSION;
    hdr.SRC_NODE = 0x01;
    hdr.DST_NODE = 0x02;
    hdr.SRC_PORT = 1;
    hdr.DST_PORT = 2;
    hdr.SEQ = 0;
    hdr.PAYLOAD_LEN = 1;

    uint8_t encBuf[128]{};
    size_t encLen = 0;
    Status s = NcpEncode(hdr, ByteBufConst{payloadBytes, 1}, ByteBuf{encBuf, sizeof(encBuf)}, encLen);
    assert(s == Status::OK);

    // Force bad version in encoded bytes
    encBuf[0] = 99;

    NcpDecoded dec{};
    s = NcpDecode(ByteBufConst{encBuf, encLen}, dec);
    assert(s == Status::VERSION_UNSUP);
}

int main() {
    test_roundtrip();
    test_crc_fail();
    test_version_fail();
    std::printf("NCP packet tests: OK\n");
    return 0;
}
