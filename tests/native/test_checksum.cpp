#include "argos_checksum.h"

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); std::abort(); } } while (false)

void put16(std::uint8_t* p, std::uint16_t value) {
    p[0] = static_cast<std::uint8_t>(value >> 8);
    p[1] = static_cast<std::uint8_t>(value);
}

void test_rfc1071_vector() {
    constexpr std::array<std::uint8_t, 9> bytes =
        {'1','2','3','4','5','6','7','8','9'};
    CHECK(argos::checksum::internet_checksum(bytes) == 0xF62A);
}

void test_ipv4_header() {
    std::array<std::uint8_t, 20> header{};
    header[0] = 0x45;
    put16(header.data() + 2, 20);
    header[8] = 64;
    header[9] = 17;
    header[12] = 192; header[13] = 0; header[14] = 2; header[15] = 1;
    header[16] = 198; header[17] = 51; header[18] = 100; header[19] = 2;
    const auto expected = argos::checksum::internet_checksum(header);
    put16(header.data() + 10, expected);
    auto result = argos::checksum::validate_ipv4_header(header);
    CHECK(result.state == argos::checksum::ValidationState::Valid);
    CHECK(result.computed == expected);
    header[8] ^= 1;
    CHECK(argos::checksum::validate_ipv4_header(header).state ==
          argos::checksum::ValidationState::Invalid);
    CHECK(argos::checksum::validate_ipv4_header(
        header, argos::checksum::OffloadState::Offloaded).state ==
          argos::checksum::ValidationState::Offloaded);
    CHECK(argos::checksum::validate_ipv4_header(
        std::span<const std::uint8_t>(header.data(), 19)).state ==
          argos::checksum::ValidationState::Unverifiable);
}


void test_ipv4_header_with_options() {
    std::array<std::uint8_t, 24> header{};
    header[0] = 0x46; // IPv4, IHL=6 (24-byte header including options).
    put16(header.data() + 2, 24);
    header[8] = 64;
    header[9] = 17;
    header[12] = 192; header[13] = 0; header[14] = 2; header[15] = 1;
    header[16] = 198; header[17] = 51; header[18] = 100; header[19] = 2;
    header[20] = 1; header[21] = 1; header[22] = 1; header[23] = 1; // NOP options.
    const auto expected = argos::checksum::internet_checksum(header);
    put16(header.data() + 10, expected);
    CHECK(argos::checksum::validate_ipv4_header(header).state ==
          argos::checksum::ValidationState::Valid);
}

void test_tcp_ipv4() {
    std::array<std::uint8_t, 12> pseudo{};
    pseudo[0] = 192; pseudo[2] = 2; pseudo[3] = 1;
    pseudo[4] = 198; pseudo[5] = 51; pseudo[6] = 100; pseudo[7] = 2;
    pseudo[9] = 6;
    put16(pseudo.data() + 10, 20);

    std::array<std::uint8_t, 20> tcp{};
    put16(tcp.data(), 50000); put16(tcp.data() + 2, 443);
    tcp[12] = 0x50;
    const auto expected = argos::checksum::transport_checksum(pseudo, tcp, 16);
    put16(tcp.data() + 16, expected);

    argos::checksum::ChecksumContext context{};
    context.ip_version = argos::checksum::IpVersion::IPv4;
    CHECK(argos::checksum::validate_tcp_segment(pseudo, tcp, context).state ==
          argos::checksum::ValidationState::Valid);
    tcp[19] ^= 0x01;
    CHECK(argos::checksum::validate_tcp_segment(pseudo, tcp, context).state ==
          argos::checksum::ValidationState::Invalid);
    tcp[19] ^= 0x01;
    tcp[16] = 0; tcp[17] = 0;
    CHECK(argos::checksum::validate_tcp_segment(pseudo, tcp, context).state ==
          argos::checksum::ValidationState::Invalid);
    context.offload = argos::checksum::OffloadState::Offloaded;
    CHECK(argos::checksum::validate_tcp_segment(pseudo, tcp, context).state ==
          argos::checksum::ValidationState::Offloaded);
}

void test_udp_absence_rules() {
    std::array<std::uint8_t, 12> pseudo4{};
    pseudo4[9] = 17;
    put16(pseudo4.data() + 10, 8);
    std::array<std::uint8_t, 8> udp{};
    put16(udp.data() + 4, 8);

    argos::checksum::ChecksumContext v4{};
    v4.ip_version = argos::checksum::IpVersion::IPv4;
    CHECK(argos::checksum::validate_udp_datagram(pseudo4, udp, v4).state ==
          argos::checksum::ValidationState::NotPresent);

    std::array<std::uint8_t, 40> pseudo6{};
    pseudo6[35] = 8;
    pseudo6[39] = 17;
    argos::checksum::ChecksumContext v6{};
    v6.ip_version = argos::checksum::IpVersion::IPv6;
    CHECK(argos::checksum::validate_udp_datagram(pseudo6, udp, v6).state ==
          argos::checksum::ValidationState::Invalid);
    v6.ipv6_udp_zero_checksum_permitted = true;
    CHECK(argos::checksum::validate_udp_datagram(pseudo6, udp, v6).state ==
          argos::checksum::ValidationState::NotPresent);
    pseudo6[39] = 6; // Protocol mismatch.
    CHECK(argos::checksum::validate_udp_datagram(pseudo6, udp, v6).state ==
          argos::checksum::ValidationState::Unverifiable);
}
} // namespace

int main() {
    test_rfc1071_vector();
    test_ipv4_header();
    test_ipv4_header_with_options();
    test_tcp_ipv4();
    test_udp_absence_rules();
    return 0;
}
