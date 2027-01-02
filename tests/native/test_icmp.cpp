// Pruebas de límites, endianess, préstamo de memoria y clasificación por versión.
#include "argos_icmp.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <string_view>
namespace {
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"FAIL %s:%d: %s\\n",__FILE__,__LINE__,#x); std::abort(); } } while(false)
void test_lengths() {
    std::array<std::uint8_t,8> b{};
    for (std::size_t n=0;n<8;++n)
        CHECK(argos::icmp::parse(argos::icmp::IpVersion::IPv4,{b.data(),n}).status==argos::icmp::ParseStatus::Truncated);
    CHECK(argos::icmp::parse(static_cast<argos::icmp::IpVersion>(5),b).status==argos::icmp::ParseStatus::Unsupported);
}
void test_fields_and_borrow() {
    std::array<std::uint8_t,12> b{3,3,0x12,0x34,1,2,3,4,0xAA,0xBB,0xCC,0xDD};
    const auto r=argos::icmp::parse(argos::icmp::IpVersion::IPv4,b);
    CHECK(r.status==argos::icmp::ParseStatus::Valid && r.message.type==3 && r.message.code==3);
    CHECK(r.message.checksum==0x1234 && r.message.rest_of_header==0x01020304u);
    CHECK(r.message.data.data()==b.data()+8 && r.message.data.size()==4 && r.message.data[0]==0xAA);
}
void test_type_spaces() {
    using argos::icmp::IpVersion;
    CHECK(argos::icmp::is_error(IpVersion::IPv4,3));
    CHECK(!argos::icmp::is_error(IpVersion::IPv4,8));
    CHECK(argos::icmp::is_error(IpVersion::IPv6,2));
    CHECK(!argos::icmp::is_error(IpVersion::IPv6,8));
    CHECK(std::string_view(argos::icmp::type_name(IpVersion::IPv6,2))=="Packet Too Big");
}
}

void test_unknown_type_and_code() {
    using argos::icmp::IpVersion;
    std::array<std::uint8_t, 8> bytes{255, 255, 0, 0, 0, 0, 0, 0};
    const auto parsed = argos::icmp::parse(IpVersion::IPv4, bytes);
    CHECK(parsed.status == argos::icmp::ParseStatus::Valid);
    CHECK(parsed.message.type == 255 && parsed.message.code == 255);
    CHECK(std::string_view(argos::icmp::type_name(IpVersion::IPv4, 255))
              .find("Unknown") != std::string_view::npos);
    CHECK(!argos::icmp::is_error(IpVersion::IPv4, 255));
}

int main(){test_lengths();test_fields_and_borrow();test_type_spaces();test_unknown_type_and_code();}
