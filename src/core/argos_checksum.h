// =============================================================================
// ARGOS — Internet checksums (C++20)
// =============================================================================
// Implementa cálculo y validación independiente para IPv4, TCP y UDP.
// Las funciones consumen spans prestados: no retienen punteros ni asignan memoria.
//
// El llamador debe construir la pseudo-cabecera a partir de las direcciones IP
// reales y del protocolo/longitud de capa superior. La validación comprueba
// además el tamaño y los campos de protocolo/longitud de esa pseudo-cabecera.
//
// RFC principales:
//   RFC 1071: algoritmo de checksum de Internet.
//   RFC 768: UDP sobre IPv4 (checksum cero significa no suministrado).
//   RFC 9293: checksum TCP obligatorio.
//   RFC 8200: pseudo-cabecera IPv6 y UDP checksum obligatorio por defecto.
// =============================================================================
#pragma once

#include <cstdint>
#include <span>

namespace argos::checksum {

enum class ValidationState : std::uint8_t {
    Valid,
    Invalid,
    Offloaded,    // La captura confirma offload; el motor no recalculó el valor.
    NotPresent,   // Ausencia permitida por el protocolo (UDP sobre IPv4).
    Unverifiable  // Truncado, contexto incoherente o metadatos insuficientes.
};

enum class IpVersion : std::uint8_t { IPv4 = 4, IPv6 = 6 };

enum class OffloadState : std::uint8_t {
    Unknown,             // No se recibieron metadatos fiables del backend.
    NotOffloaded,        // El backend confirma que no se aplicó offload.
    Offloaded            // El backend confirma descarga/verificación hardware.
};

struct ChecksumContext {
    IpVersion ip_version{IpVersion::IPv4};
    OffloadState offload{OffloadState::Unknown};
    // Excepción explícita RFC 6936 para UDP/IPv6 zero-checksum tunnel mode.
    // Debe activarla únicamente el analizador que conozca el túnel/puerto.
    bool ipv6_udp_zero_checksum_permitted{false};
};

struct ValidationResult {
    ValidationState state{ValidationState::Unverifiable};
    std::uint16_t computed{0}; // Valor que se transmitiría, en orden numérico host.
};

// Calcula complemento a uno RFC 1071. Los pares se interpretan big-endian;
// para longitud impar, el último octeto ocupa la mitad de mayor peso.
[[nodiscard]] std::uint16_t internet_checksum(
    std::span<const std::uint8_t> data) noexcept;

// Devuelve el checksum esperado para pseudo-cabecera + segmento, tratando
// checksum_offset y checksum_width como bytes que deben sumarse a cero.
// La pseudo-cabecera debe tener longitud par (las IPv4/IPv6 estándar la tienen).
[[nodiscard]] std::uint16_t transport_checksum(
    std::span<const std::uint8_t> pseudo_header,
    std::span<const std::uint8_t> segment,
    std::size_t checksum_offset) noexcept;

// Comprueba IPv4 versión, IHL exacto y checksum del encabezado completo.
[[nodiscard]] ValidationResult validate_ipv4_header(
    std::span<const std::uint8_t> header,
    OffloadState offload = OffloadState::Unknown) noexcept;

// Pseudo-header IPv4: 12 bytes, protocolo TCP (6), longitud TCP en bytes 10-11.
// Pseudo-header IPv6: 40 bytes, longitud TCP uint32 en bytes 32-35,
// tres bytes cero y Next Header TCP (6) en byte 39.
[[nodiscard]] ValidationResult validate_tcp_segment(
    std::span<const std::uint8_t> pseudo_header,
    std::span<const std::uint8_t> segment,
    ChecksumContext context = {}) noexcept;

// Pseudo-header IPv4/IPv6 con protocolo UDP (17) y longitud UDP coherente.
// UDP checksum cero: NotPresent solo en IPv4; IPv6 es Invalid salvo que el
// llamador habilite explícitamente el modo de túnel autorizado.
[[nodiscard]] ValidationResult validate_udp_datagram(
    std::span<const std::uint8_t> pseudo_header,
    std::span<const std::uint8_t> datagram,
    ChecksumContext context = {}) noexcept;

} // namespace argos::checksum
