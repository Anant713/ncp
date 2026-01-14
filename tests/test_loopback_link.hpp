#pragma once
#include <cstdint>
#include <cstring>

#include "ncp_link.hpp"
#include "ncp_status.hpp"

struct LoopbackLinkCtx {
    ncp::NcpLinkInfo INFO{};
    bool HAS = false;
    uint16_t LEN = 0;
    uint8_t BUF[512]{};
};

static inline ncp::NcpLinkInfo LoopInfo(void* ctx) {
    return static_cast<LoopbackLinkCtx*>(ctx)->INFO;
}

static inline ncp::Status LoopTryWrite(void* ctx, const uint8_t* data, uint16_t len) {
    auto* c = static_cast<LoopbackLinkCtx*>(ctx);
    if (len > sizeof(c->BUF)) return ncp::Status::TOO_LARGE;
    std::memcpy(c->BUF, data, len);
    c->LEN = len;
    c->HAS = true;
    return ncp::Status::OK;
}

static inline ncp::Status LoopTryRead(void* ctx, ncp::NcpRxFrame& out) {
    auto* c = static_cast<LoopbackLinkCtx*>(ctx);
    if (!c->HAS) return ncp::Status::NO_DATA;
    if (out.CAPACITY < c->LEN) return ncp::Status::TOO_LARGE;

    std::memcpy(out.DATA, c->BUF, c->LEN);
    out.LEN = c->LEN;

    c->HAS = false;
    c->LEN = 0;
    return ncp::Status::OK;
}

static inline ncp::NcpLink MakeLoopbackLink(LoopbackLinkCtx& ctx, ncp::InterfaceId linkId, uint16_t mtu) {
    ctx.INFO.LINK_ID = linkId;
    ctx.INFO.MTU_BYTES = mtu;
    ctx.INFO.FRAG_ALLOWED = false;

    ncp::NcpLink L{};
    L.CTX = &ctx;
    L.INFO = &LoopInfo;
    L.TRY_READ = &LoopTryRead;
    L.TRY_WRITE = &LoopTryWrite;
    return L;
}
