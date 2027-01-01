// ARGOS — parser de metadatos ICMPv4/ICMPv6 (C++20).
//
// CONTRATO: recibe exclusivamente el mensaje ICMP, sin cabecera IP. Lee el
// encabezado común de 8 bytes y devuelve una vista prestada de los bytes
// restantes. No copia, reserva memoria ni conserva punteros.
//
// IMPORTANTE: ParseStatus::Valid solo significa que la estructura común está
// completa. NO significa que el checksum sea correcto. ICMPv4 valida el mensaje;
// ICMPv6 necesita además la pseudo-cabecera IPv6. Esa operación debe realizarse
// en argos_checksum con direcciones y metadatos del backend.
//
// RFC: 792 (ICMPv4), 4443 (ICMPv6).
#pragma once
#include <cstdint>
#include <span>
namespace argos::icmp {
enum class IpVersion : std::uint8_t { IPv4 = 4, IPv6 = 6 };
enum class ParseStatus : std::uint8_t { Valid, Truncated, Unsupported };
struct IcmpMessage final {
    IpVersion version{IpVersion::IPv4};
    std::uint8_t type{0};
    std::uint8_t code{0};
    std::uint16_t checksum{0}; // Convertido desde network byte order.
    std::uint32_t rest_of_header{0}; // Cuatro octetos conservados sin interpretar.
    std::span<const std::uint8_t> data{}; // Vista prestada; no sobrevive al buffer.
};
struct ParseResult final {
    ParseStatus status{ParseStatus::Truncated};
    IcmpMessage message{};
};
// Lee Type, Code, Checksum y Rest of Header con accesos byte a byte seguros.
[[nodiscard]] ParseResult parse(IpVersion version,
                                std::span<const std::uint8_t> bytes) noexcept;
// Los tipos de error son diferentes entre ICMPv4 e ICMPv6.
[[nodiscard]] bool is_error(IpVersion version, std::uint8_t type) noexcept;
// Nombre estático para telemetría; nunca devuelve nullptr.
[[nodiscard]] const char* type_name(IpVersion version, std::uint8_t type) noexcept;
} // namespace argos::icmp
