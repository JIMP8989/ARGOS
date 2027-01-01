// ARGOS — bounded IP fragment reassembly implementation.
#include "argos_ip_reassembly.h"
#include <algorithm>
#include <cstring>
#include <limits>
#include <stdexcept>

namespace argos::ip {
namespace {
bool multiply_ok(std::size_t a, std::size_t b, std::size_t& out) noexcept {
    if (a && b > std::numeric_limits<std::size_t>::max()/a) return false;
    out = a*b; return true;
}
bool end_ok(std::uint32_t offset, std::size_t length, std::uint32_t& end) noexcept {
    if (length > std::numeric_limits<std::uint32_t>::max()-offset) return false;
    end = offset + static_cast<std::uint32_t>(length); return true;
}
}
ReassemblyConfig IpReassembler::validate_config(const ReassemblyConfig& c) {
    // Validate the budget BEFORE constructing BufferPool: member initializers
    // execute before the constructor body, so validation there would be too late.
    if (!c.max_contexts || !c.max_datagram_size || !c.max_fragments_per_datagram || !c.timeout_ms)
        throw std::invalid_argument("IpReassembler: limits must be non-zero");
    std::size_t payload=0, ranges=0, metadata=0, aligned_block=0, per_context=0;
    const std::size_t alignment=alignof(std::max_align_t);
    if (c.max_datagram_size > std::numeric_limits<std::size_t>::max()-(alignment-1))
        throw std::length_error("IpReassembler: aligned block size overflow");
    aligned_block=((c.max_datagram_size+alignment-1)/alignment)*alignment;
    if (!multiply_ok(c.max_contexts,aligned_block,payload) ||
        !multiply_ok(c.max_fragments_per_datagram,sizeof(Range),ranges) ||
        ranges > std::numeric_limits<std::size_t>::max()-sizeof(Context) ||
        ranges+sizeof(Context) > std::numeric_limits<std::size_t>::max()-
            (sizeof(std::size_t)+sizeof(std::uint8_t)+sizeof(std::uint64_t)))
        throw std::length_error("IpReassembler: metadata size overflow");
    // Include BufferPool's per-slot free-index, allocation and generation arrays.
    per_context=sizeof(Context)+ranges+sizeof(std::size_t)+sizeof(std::uint8_t)+sizeof(std::uint64_t);
    if (!multiply_ok(c.max_contexts,per_context,metadata) ||
        payload > c.max_memory_bytes || metadata > c.max_memory_bytes-payload)
        throw std::length_error("IpReassembler: memory budget exceeded");
    return c;
}
IpReassembler::IpReassembler(const ReassemblyConfig& c)
    : config_(validate_config(c)),
      pool_(config_.max_datagram_size, config_.max_contexts) {
    // Reserve every interval vector now: add() performs no dynamic allocation.
    contexts_.reserve(config_.max_contexts);
    for (std::size_t i=0;i<config_.max_contexts;++i) {
        contexts_.emplace_back();
        contexts_.back().ranges.reserve(config_.max_fragments_per_datagram);
    }
}
IpReassembler::~IpReassembler() {
    for (auto& c:contexts_) if (c.active) discard(c);
}
bool IpReassembler::valid_key(const FragmentKey& k) const noexcept {
    if (k.version==IpVersion::IPv4) {
        for (std::size_t i=0;i<12;++i)
            if (k.source[i] || k.destination[i]) return false;
        return k.identification<=0xFFFFu;
    }
    return k.version==IpVersion::IPv6;
}
std::size_t IpReassembler::find_context(const FragmentKey& k) const noexcept {
    for (std::size_t i=0;i<contexts_.size();++i)
        if (contexts_[i].active && contexts_[i].key==k) return i;
    return contexts_.size();
}
std::size_t IpReassembler::find_free_context() const noexcept {
    for (std::size_t i=0;i<contexts_.size();++i) if (!contexts_[i].active) return i;
    return contexts_.size();
}
void IpReassembler::discard(Context& c) noexcept {
    if (!c.active) return;
    pool_.release(c.buffer); c.buffer={}; c.ranges.clear();
    c.final_length=0; c.has_final_length=false; c.first_seen_ms=0; c.active=false;
    --active_contexts_;
}
bool IpReassembler::is_complete(const Context& c) const noexcept {
    if (!c.has_final_length || c.ranges.empty()) return false;
    std::uint32_t covered=0;
    for (const auto& r:c.ranges) {
        if (r.begin!=covered) return false;
        covered=r.end;
    }
    return covered==c.final_length;
}
AddResult IpReassembler::add(const FragmentKey& key, std::uint32_t offset, bool more,
    std::span<const std::byte> bytes, std::uint64_t now) noexcept {
    if (!valid_key(key) || bytes.empty() || offset%8u ||
        (more && bytes.size()%8u) || bytes.size()>std::numeric_limits<std::uint32_t>::max())
        return {AddStatus::Invalid,{},0};
    std::uint32_t end=0;
    if (!end_ok(offset,bytes.size(),end) || end>config_.max_datagram_size)
        return {AddStatus::Invalid,{},0};

    std::size_t index=find_context(key);
    if (index==contexts_.size()) {
        index=find_free_context();
        if (index==contexts_.size()) { ++resource_drops_; return {AddStatus::ResourceLimit,{},0}; }
        auto handle=pool_.acquire();
        if (!handle) { ++resource_drops_; return {AddStatus::ResourceLimit,{},0}; }
        auto& fresh=contexts_[index];
        fresh.active=true; fresh.key=key; fresh.buffer=handle; fresh.ranges.clear();
        fresh.final_length=0; fresh.has_final_length=false; fresh.first_seen_ms=now;
        ++active_contexts_;
    }
    auto& c=contexts_[index];
    // Monotonic-clock contract: a backwards timestamp invalidates this context.
    if (now<c.first_seen_ms) { discard(c); ++rejected_datagrams_; return {AddStatus::Rejected,{},0}; }
    if (c.has_final_length && (end>c.final_length || (more && end>=c.final_length))) {
        discard(c); ++rejected_datagrams_; return {AddStatus::Rejected,{},0};
    }
    if (!more) {
        if (c.has_final_length && c.final_length!=end) {
            discard(c); ++rejected_datagrams_; return {AddStatus::Rejected,{},0};
        }
        for (const auto& r:c.ranges) if (r.end>end) {
            discard(c); ++rejected_datagrams_; return {AddStatus::Rejected,{},0};
        }
    }
    // Reject all IPv6 overlaps (including exact duplicates). IPv4 accepts only
    // exact, byte-identical retransmissions; all other overlap destroys context.
    for (const auto& r:c.ranges) {
        if (offset<r.end && end>r.begin) {
            const bool exact=offset==r.begin && end==r.end;
            const bool same=exact && r.more_fragments==more &&
                std::memcmp(c.buffer.data+offset,bytes.data(),bytes.size())==0;
            if (same && key.version==IpVersion::IPv4) {
                ++duplicate_fragments_; return {AddStatus::Duplicate,{},0};
            }
            discard(c); ++rejected_datagrams_; return {AddStatus::Rejected,{},0};
        }
    }
    if (c.ranges.size()>=config_.max_fragments_per_datagram) {
        discard(c); ++resource_drops_; return {AddStatus::ResourceLimit,{},0};
    }
    std::memcpy(c.buffer.data+offset,bytes.data(),bytes.size());
    c.ranges.push_back({offset,end,more});
    std::sort(c.ranges.begin(),c.ranges.end(),
        [](const Range& a,const Range& b){return a.begin<b.begin;});
    if (!more) { c.final_length=end; c.has_final_length=true; }
    ++accepted_fragments_;
    if (!is_complete(c)) return {AddStatus::Pending,{},0};

    // Transfer the lease: the pool slot remains allocated until caller releases it.
    const auto result_handle=c.buffer;
    const auto result_length=static_cast<std::size_t>(c.final_length);
    c.buffer={}; c.ranges.clear(); c.final_length=0; c.has_final_length=false;
    c.first_seen_ms=0; c.active=false; --active_contexts_; ++completed_datagrams_;
    return {AddStatus::Complete,result_handle,result_length};
}
std::size_t IpReassembler::expire(std::uint64_t now) noexcept {
    std::size_t count=0;
    for (auto& c:contexts_) {
        if (c.active && now>=c.first_seen_ms && now-c.first_seen_ms>=config_.timeout_ms) {
            discard(c); ++expired_datagrams_; ++count;
        }
    }
    return count;
}
void IpReassembler::release_completed(memory::BufferHandle h) noexcept { pool_.release(h); }
ReassemblyStats IpReassembler::stats() const noexcept {
    return {accepted_fragments_,completed_datagrams_,duplicate_fragments_,
        rejected_datagrams_,expired_datagrams_,resource_drops_,active_contexts_};
}
std::size_t IpReassembler::active_contexts() const noexcept { return active_contexts_; }
std::size_t IpReassembler::max_datagram_size() const noexcept { return config_.max_datagram_size; }
} // namespace argos::ip
