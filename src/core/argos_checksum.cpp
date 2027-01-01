// =============================================================================
// ARGOS — Internet checksums implementation (C++20)
// =============================================================================
#include "argos_checksum.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace argos::checksum {
namespace {

class OnesComplementAccumulator final {
public:
    // Mantiene la alineación entre spans consecutivos. Si un span termina
    // después del byte alto, el primer byte del siguiente completa esa palabra.
    void add(std::span<const std::uint8_t> bytes) noexcept {
        for (const std::uint8_t byte : bytes) {
            if (!has_pending_) {
                pending_high_ = byte;
                has_pending_ = true;
            } else {
                sum_ += (static_cast<std::uint32_t>(pending_high_) << 8) | byte;
                has_pending_ = false;
                fold();
            }
        }
    }

    void add_zero(std::size_t count) noexcept {
        static constexpr std::array<std::uint8_t, 16> zeros{};
        while (count != 0) {
            const std::size_t part = count < zeros.size() ? count : zeros.size();
            add(std::span<const std::uint8_t>(zeros.data(), part));
            count -= part;
        }
    }

    [[nodiscard]] std::uint16_t checksum() noexcept {
        if (has_pending_) {
            sum_ += static_cast<std::uint32_t>(pending_high_) << 8;
            has_pending_ = false;
        }
        fold();
        return static_cast<std::uint16_t>(~static_cast<std::uint16_t>(sum_));
    }

private:
    void fold() noexcept {
        // El acumulador se pliega tras cada palabra: nunca crece sin límite.
        sum_ = (sum_ & 0xFFFFu) + (sum_ >> 16);
    }
    std::uint32_t sum_{0};
    std::uint8_t pending_high_{0};
    bool has_pending_{false};
};

[[nodiscard]] std::uint16_t read_be16(const std::uint8_t* p) noexcept {
    return static_cast<std::uint16_t>(
        (static_cast<std::uint16_t>(p[0]) << 8) | p[1]);
}
[[nodiscard]] std::uint32_t read_be32(const std::uint8_t* p) noexcept {
    return (static_cast<std::uint32_t>(p[0]) << 24) |
           (static_cast<std::uint32_t>(p[1]) << 16) |
           (static_cast<std::uint32_t>(p[2]) << 8) |
           static_cast<std::uint32_t>(p[3]);
}

[[nodiscard]] bool valid_pseudo_header(
    std::span<const std::uint8_t> pseudo, IpVersion version,
    std::uint8_t protocol, std::size_t length) noexcept {
    if (version == IpVersion::IPv4) {
        if (pseudo.size() != 12 || length > 0xFFFFu) return false;
        return pseudo[8] == 0 && pseudo[9] == protocol &&
               read_be16(pseudo.data() + 10) == length;
    }
    if (version == IpVersion::IPv6) {
        if (pseudo.size() != 40 || length > 0xFFFFFFFFu) return false;
        return pseudo[36] == 0 && pseudo[37] == 0 && pseudo[38] == 0 &&
               pseudo[39] == protocol &&
               read_be32(pseudo.data() + 32) == length;
    }
    return false;
}

[[nodiscard]] ValidationResult unverifiable() noexcept {
    return {ValidationState::Unverifiable, 0};
}
[[nodiscard]] ValidationResult invalid() noexcept {
    return {ValidationState::Invalid, 0};
}

[[nodiscard]] ValidationResult validate_transport(
    std::span<const std::uint8_t> pseudo,
    std::span<const std::uint8_t> segment,
    std::size_t checksum_offset,
    std::uint8_t protocol,
    ChecksumContext context,
    bool udp) noexcept {
    const std::size_t minimum = udp ? 8u : 20u;
    if (segment.size() < minimum) return unverifiable();

    // Validar primero la estructura. Un indicador de offload no convierte un
    // paquete truncado ni una pseudo-cabecera incoherente en un paquete válido.
    if (!valid_pseudo_header(pseudo, context.ip_version, protocol, segment.size()))
        return unverifiable();

    if (udp) {
        const std::uint16_t udp_length = read_be16(segment.data() + 4);
        if (udp_length < 8 || udp_length != segment.size()) return invalid();
    } else {
        const std::size_t tcp_header_length =
            static_cast<std::size_t>(segment[12] >> 4) * 4u;
        if (tcp_header_length < 20 || tcp_header_length > segment.size())
            return invalid();
    }

    if (context.offload == OffloadState::Offloaded)
        return {ValidationState::Offloaded, 0};

    const std::uint16_t stored = read_be16(segment.data() + checksum_offset);
    if (stored == 0) {
        if (!udp) return invalid(); // TCP checksum es obligatorio.
        if (context.ip_version == IpVersion::IPv4)
            return {ValidationState::NotPresent, 0};
        if (context.ipv6_udp_zero_checksum_permitted)
            return {ValidationState::NotPresent, 0};
        return invalid();
    }

    const std::uint16_t computed = transport_checksum(pseudo, segment, checksum_offset);
    const std::uint16_t wire_value = static_cast<std::uint16_t>(computed == 0 ? 0xFFFFu : computed);
    return {wire_value == stored ? ValidationState::Valid : ValidationState::Invalid,
            wire_value};
}

} // namespace

std::uint16_t internet_checksum(std::span<const std::uint8_t> data) noexcept {
    OnesComplementAccumulator accumulator;
    accumulator.add(data);
    return accumulator.checksum();
}

std::uint16_t transport_checksum(
    std::span<const std::uint8_t> pseudo_header,
    std::span<const std::uint8_t> segment,
    std::size_t checksum_offset) noexcept {
    if (checksum_offset > segment.size() || segment.size() - checksum_offset < 2)
        return 0;
    OnesComplementAccumulator accumulator;
    accumulator.add(pseudo_header);
    accumulator.add(segment.first(checksum_offset));
    accumulator.add_zero(2);
    accumulator.add(segment.subspan(checksum_offset + 2));
    return accumulator.checksum();
}

ValidationResult validate_ipv4_header(
    std::span<const std::uint8_t> header, OffloadState offload) noexcept {
    if (header.size() < 20) return unverifiable();
    if ((header[0] >> 4) != 4) return invalid();

    const std::size_t ihl = static_cast<std::size_t>(header[0] & 0x0Fu) * 4u;
    if (ihl < 20 || ihl > 60 || ihl != header.size()) return invalid();
    if (read_be16(header.data() + 2) < ihl) return invalid();

    if (offload == OffloadState::Offloaded)
        return {ValidationState::Offloaded, 0};

    const std::uint16_t stored = read_be16(header.data() + 10);
    std::array<std::uint8_t, 60> copy{};
    for (std::size_t i = 0; i < header.size(); ++i) copy[i] = header[i];
    copy[10] = 0;
    copy[11] = 0;
    const std::uint16_t computed =
        internet_checksum(std::span<const std::uint8_t>(copy.data(), header.size()));

    return {internet_checksum(header) == 0 && stored == computed
                ? ValidationState::Valid : ValidationState::Invalid,
            computed};
}

ValidationResult validate_tcp_segment(
    std::span<const std::uint8_t> pseudo_header,
    std::span<const std::uint8_t> segment,
    ChecksumContext context) noexcept {
    return validate_transport(pseudo_header, segment, 16, 6, context, false);
}

ValidationResult validate_udp_datagram(
    std::span<const std::uint8_t> pseudo_header,
    std::span<const std::uint8_t> datagram,
    ChecksumContext context) noexcept {
    return validate_transport(pseudo_header, datagram, 6, 17, context, true);
}

} // namespace argos::checksum
