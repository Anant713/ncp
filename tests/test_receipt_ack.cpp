#include <cassert>
#include <cstring>

#include "ncp.hpp"

using namespace ncp;

struct Link {
    uint8_t input[32]{};
    uint16_t inputSize = 0;
    uint8_t output[32]{};
    uint16_t outputSize = 0;
    unsigned writes = 0;
    bool failWrite = false;
};

static NcpLinkInfo Info(void*) { return {7, 32, true}; }
static Status Read(void* ctx, NcpRxFrame& frame) {
    auto& link = *static_cast<Link*>(ctx);
    if (!link.inputSize) return Status::NO_DATA;
    assert(frame.CAPACITY >= link.inputSize);
    std::memcpy(frame.DATA, link.input, link.inputSize);
    frame.LEN = link.inputSize;
    link.inputSize = 0;
    return Status::OK;
}
static Status Write(void* ctx, const uint8_t* data, uint16_t size) {
    auto& link = *static_cast<Link*>(ctx);
    ++link.writes;
    if (link.failWrite) return Status::BUSY;
    assert(size <= sizeof(link.output));
    std::memcpy(link.output, data, size);
    link.outputSize = size;
    return Status::OK;
}

struct Receiver { Link* link; unsigned calls = 0; unsigned writesAtCall = 0; size_t expectedSize = 20; };
static Status Receive(void* ctx, const NcpDecoded& packet) {
    auto& receiver = *static_cast<Receiver*>(ctx);
    ++receiver.calls;
    receiver.writesAtCall = receiver.link->writes;
    assert(packet.payload.SIZE == receiver.expectedSize);
    for (size_t i = 0; i < packet.payload.SIZE; ++i)
        assert(packet.payload.DATA[i] == i);
    return Status::OK;
}

static void Inject(Link& link, const NcpHeader& header, ByteBufConst payload) {
    size_t size = 0;
    assert(!link.inputSize);
    assert(NcpEncode(header, payload, {link.input, sizeof(link.input)}, size) == Status::OK);
    link.inputSize = static_cast<uint16_t>(size);
}

int main() {
    Ncp node;
    NcpConfig config{};
    config.LOCAL_NODE = 2;
    assert(node.Init(config, nullptr) == Status::OK);
    Link link{};
    assert(node.AddLink({&link, Info, Read, Write}) == Status::OK);
    Receiver receiver{&link};
    assert(node.RegisterPort(20, {&receiver, Receive}) == Status::OK);

    uint8_t payload[20];
    for (uint8_t i = 0; i < sizeof(payload); ++i) payload[i] = i;
    NcpHeader header{};
    header.SRC_NODE = 1; header.DST_NODE = 2;
    header.SRC_PORT = 10; header.DST_PORT = 20; header.SEQ = 42;
    header.FLAGS = NCP_FLAG(NcpFlag::ACK_REQUESTED) | NCP_FLAG(NcpFlag::IS_FRAGMENT);
    header.total_to_send = 2; header.curr_index = 1; header.PAYLOAD_LEN = 16;
    Inject(link, header, {payload, 16});
    assert(node.PollOnce() == Status::OK);
    assert(link.writes == 0 && receiver.calls == 0);

    // A corrupt final fragment is not acknowledged or delivered.
    header.curr_index = 2; header.PAYLOAD_LEN = 4;
    Inject(link, header, {payload + 16, 4});
    link.input[NCP_HEADER_WIRE_BYTES] ^= 1;
    assert(node.PollOnce() == Status::OK);
    assert(link.writes == 0 && receiver.calls == 0);
    Inject(link, header, {payload + 16, 4});
    assert(node.PollOnce() == Status::OK);
    assert(link.writes == 1 && receiver.calls == 1 && receiver.writesAtCall == 1);

    NcpDecoded ack{};
    assert(NcpDecode({link.output, link.outputSize}, ack) == Status::OK);
    assert(ack.hdr.FLAGS == NCP_FLAG(NcpFlag::IS_ACK));
    assert(ack.hdr.SRC_NODE == 2 && ack.hdr.DST_NODE == 1);
    assert(ack.hdr.SRC_PORT == 20 && ack.hdr.DST_PORT == 10);
    assert(ack.hdr.SEQ == 42 && ack.payload.SIZE == 0);
    assert(node.GetHealth().ACK_TX_OK == 1);

    // A local ACK is consumed as control traffic, not dispatched or ACKed.
    NcpHeader incomingAck{};
    incomingAck.FLAGS = NCP_FLAG(NcpFlag::IS_ACK);
    incomingAck.SRC_NODE = 1; incomingAck.DST_NODE = 2;
    incomingAck.SRC_PORT = 10; incomingAck.DST_PORT = 20;
    Inject(link, incomingAck, {});
    assert(node.PollOnce() == Status::OK);
    assert(receiver.calls == 1 && link.writes == 1 && node.GetHealth().ACK_RX == 1);

    // A failed ACK transmission is visible and does not suppress delivery.
    link.failWrite = true;
    header.SEQ = 43; header.curr_index = 1; header.PAYLOAD_LEN = 16;
    Inject(link, header, {payload, 16});
    assert(node.PollOnce() == Status::OK);
    header.curr_index = 2; header.PAYLOAD_LEN = 4;
    Inject(link, header, {payload + 16, 4});
    assert(node.PollOnce() == Status::OK);
    assert(node.GetHealth().ACK_TX_FAIL == 1 && receiver.calls == 2);

    // A message that does not request an ACK produces none.
    link.failWrite = false;
    header.SEQ = 44; header.FLAGS = NCP_FLAG(NcpFlag::IS_FRAGMENT);
    header.curr_index = 1; header.PAYLOAD_LEN = 16;
    Inject(link, header, {payload, 16});
    assert(node.PollOnce() == Status::OK);
    header.curr_index = 2; header.PAYLOAD_LEN = 4;
    Inject(link, header, {payload + 16, 4});
    assert(node.PollOnce() == Status::OK);
    assert(link.writes == 2 && receiver.calls == 3);

    // Unfragmented messages receive the same receipt ACK after decoding.
    receiver.expectedSize = 5;
    header.FLAGS = NCP_FLAG(NcpFlag::ACK_REQUESTED);
    header.SEQ = 45; header.curr_index = 1; header.total_to_send = 1;
    header.PAYLOAD_LEN = 5;
    Inject(link, header, {payload, 5});
    assert(node.PollOnce() == Status::OK);
    assert(link.writes == 3 && receiver.calls == 4 && receiver.writesAtCall == 3);
    assert(NcpDecode({link.output, link.outputSize}, ack) == Status::OK);
    assert(ack.hdr.SEQ == 45 && node.GetHealth().ACK_TX_OK == 2);
}
