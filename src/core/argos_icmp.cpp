// Implementación sin asignaciones y sin lecturas desalineadas.
#include "argos_icmp.h"
namespace argos::icmp {
namespace {
// Los paquetes son secuencias de octetos: no reinterpretar como uint16_t/uint32_t.
constexpr std::uint16_t be16(const std::uint8_t* p) noexcept {
    return static_cast<std::uint16_t>((std::uint16_t{p[0]} << 8) | p[1]);
}
constexpr std::uint32_t be32(const std::uint8_t* p) noexcept {
    return (std::uint32_t{p[0]} << 24) | (std::uint32_t{p[1]} << 16) |
           (std::uint32_t{p[2]} << 8) | std::uint32_t{p[3]};
}
}
ParseResult parse(IpVersion version, std::span<const std::uint8_t> bytes) noexcept {
    // Rechazar enums construidos mediante cast con valores no definidos.
    if (version != IpVersion::IPv4 && version != IpVersion::IPv6)
        return {ParseStatus::Unsupported, {}};
    // Type(1) + Code(1) + Checksum(2) + Rest(4).
    if (bytes.size() < 8) return {ParseStatus::Truncated, {}};
    IcmpMessage m{};
    m.version = version;
    m.type = bytes[0];
    m.code = bytes[1];
    m.checksum = be16(bytes.data() + 2);
    m.rest_of_header = be32(bytes.data() + 4);
    // En errores suele ser un paquete citado; en Echo puede ser dato arbitrario.
    // Por eso el campo se llama data y no presupone una estructura IP interna.
    m.data = bytes.subspan(8);
    return {ParseStatus::Valid, m};
}
bool is_error(IpVersion v, std::uint8_t t) noexcept {
    if (v == IpVersion::IPv4)
        return t == 3 || t == 4 || t == 5 || t == 11 || t == 12;
    if (v == IpVersion::IPv6) return t >= 1 && t <= 4;
    return false;
}
const char* type_name(IpVersion v, std::uint8_t t) noexcept {
    if (v == IpVersion::IPv4) {
        switch (t) {
            case 0: return "Echo Reply"; case 3: return "Destination Unreachable";
            case 4: return "Source Quench (obsolete)"; case 5: return "Redirect";
            case 8: return "Echo Request"; case 9: return "Router Advertisement";
            case 10: return "Router Solicitation"; case 11: return "Time Exceeded";
            case 12: return "Parameter Problem"; case 13: return "Timestamp Request";
            case 14: return "Timestamp Reply"; default: return "Unknown ICMPv4 type";
        }
    }
    if (v == IpVersion::IPv6) {
        switch (t) {
            case 1: return "Destination Unreachable"; case 2: return "Packet Too Big";
            case 3: return "Time Exceeded"; case 4: return "Parameter Problem";
            case 128: return "Echo Request"; case 129: return "Echo Reply";
            case 133: return "Router Solicitation"; case 134: return "Router Advertisement";
            case 135: return "Neighbor Solicitation"; case 136: return "Neighbor Advertisement";
            case 137: return "Redirect"; default: return "Unknown ICMPv6 type";
        }
    }
    return "Unknown ICMP version";
}
} // namespace argos::icmp
