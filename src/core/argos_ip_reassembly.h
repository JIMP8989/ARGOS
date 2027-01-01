// ARGOS — bounded IPv4/IPv6 fragment payload reassembly.
// See docs/IP_REASSEMBLY.md for ownership, validation and integration contract.
#pragma once
#include "argos_buffer_pool.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace argos::ip {
enum class IpVersion : std::uint8_t { IPv4 = 4, IPv6 = 6 };
struct FragmentKey final {
    IpVersion version{IpVersion::IPv4};
    std::array<std::uint8_t,16> source{};
    std::array<std::uint8_t,16> destination{};
    std::uint32_t identification{0};
    std::uint8_t next_header{0};
    [[nodiscard]] bool operator==(const FragmentKey&) const noexcept = default;
};
struct ReassemblyConfig final {
    std::size_t max_contexts{256};
    std::size_t max_datagram_size{65535};
    std::size_t max_fragments_per_datagram{128};
    std::uint64_t timeout_ms{60000};
    std::size_t max_memory_bytes{64u*1024u*1024u};
};
enum class AddStatus : std::uint8_t { Pending, Complete, Duplicate, Invalid, Rejected, ResourceLimit };
struct AddResult final { AddStatus status{AddStatus::Invalid}; memory::BufferHandle handle{}; std::size_t length{0}; };
struct ReassemblyStats final {
    std::uint64_t accepted_fragments{0}, completed_datagrams{0}, duplicate_fragments{0};
    std::uint64_t rejected_datagrams{0}, expired_datagrams{0}, resource_drops{0};
    std::size_t active_contexts{0};
};
class IpReassembler final {
public:
    explicit IpReassembler(const ReassemblyConfig& config);
    ~IpReassembler();
    IpReassembler(const IpReassembler&) = delete;
    IpReassembler& operator=(const IpReassembler&) = delete;
    IpReassembler(IpReassembler&&) = delete;
    IpReassembler& operator=(IpReassembler&&) = delete;

    // offset_bytes is the IP fragment offset converted from 8-byte units.
    // now_ms must be monotonic. Payload bytes are copied before returning.
    [[nodiscard]] AddResult add(const FragmentKey& key, std::uint32_t offset_bytes,
        bool more_fragments, std::span<const std::byte> payload,
        std::uint64_t now_ms) noexcept;
    std::size_t expire(std::uint64_t now_ms) noexcept;
    // Complete transfers one BufferPool lease to the caller; return it exactly once.
    void release_completed(memory::BufferHandle handle) noexcept;
    [[nodiscard]] ReassemblyStats stats() const noexcept;
    [[nodiscard]] std::size_t active_contexts() const noexcept;
    [[nodiscard]] std::size_t max_datagram_size() const noexcept;
private:
    struct Range final { std::uint32_t begin{0}, end{0}; bool more_fragments{false}; };
    struct Context final {
        bool active{false};
        FragmentKey key{};
        memory::BufferHandle buffer{};
        std::vector<Range> ranges{};
        std::uint32_t final_length{0};
        bool has_final_length{false};
        std::uint64_t first_seen_ms{0};
    };
    [[nodiscard]] static ReassemblyConfig validate_config(const ReassemblyConfig&);
    [[nodiscard]] std::size_t find_context(const FragmentKey&) const noexcept;
    [[nodiscard]] std::size_t find_free_context() const noexcept;
    [[nodiscard]] bool valid_key(const FragmentKey&) const noexcept;
    [[nodiscard]] bool is_complete(const Context&) const noexcept;
    void discard(Context&) noexcept;

    ReassemblyConfig config_{};
    memory::BufferPool pool_;
    std::vector<Context> contexts_{};
    std::size_t active_contexts_{0};
    std::uint64_t accepted_fragments_{0}, completed_datagrams_{0}, duplicate_fragments_{0};
    std::uint64_t rejected_datagrams_{0}, expired_datagrams_{0}, resource_drops_{0};
};
} // namespace argos::ip
