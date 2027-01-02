// Deterministic tests for bounded IPv4/IPv6 fragment payload reassembly.
#include "argos_ip_reassembly.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
namespace {
#define CHECK(x) do { if(!(x)){std::fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#x);std::exit(1);} }while(false)
using namespace argos::ip;
FragmentKey v4(unsigned id=7){FragmentKey k{};k.version=IpVersion::IPv4;k.source[12]=192;k.source[14]=2;k.source[15]=1;k.destination[12]=198;k.destination[13]=51;k.destination[14]=100;k.destination[15]=2;k.identification=id;k.next_header=17;return k;}
FragmentKey v6(unsigned id=9){FragmentKey k{};k.version=IpVersion::IPv6;k.source[0]=32;k.source[1]=1;k.source[15]=1;k.destination[0]=32;k.destination[1]=1;k.destination[15]=2;k.identification=id;k.next_header=17;return k;}
ReassemblyConfig cfg(){ReassemblyConfig c{};c.max_contexts=4;c.max_datagram_size=256;c.max_fragments_per_datagram=8;c.timeout_ms=100;c.max_memory_bytes=65536;return c;}
void ownership_and_out_of_order(){IpReassembler r(cfg());const std::array<std::byte,8>a{std::byte{'a'},std::byte{'b'},std::byte{'c'},std::byte{'d'},std::byte{'e'},std::byte{'f'},std::byte{'g'},std::byte{'h'}};const std::array<std::byte,8>b{std::byte{'i'},std::byte{'j'},std::byte{'k'},std::byte{'l'},std::byte{'m'},std::byte{'n'},std::byte{'o'},std::byte{'p'}};CHECK(r.add(v4(),8,false,b,1).status==AddStatus::Pending);auto x=r.add(v4(),0,true,a,2);CHECK(x.status==AddStatus::Complete&&x.length==16);CHECK(std::memcmp(x.handle.data,"abcdefghijklmnop",16)==0);r.release_completed(x.handle);CHECK(r.stats().completed_datagrams==1);}
void duplicates_and_v6_overlap(){IpReassembler r(cfg());std::array<std::byte,8>a{},b{};CHECK(r.add(v4(8),0,true,a,1).status==AddStatus::Pending);CHECK(r.add(v4(8),0,true,a,2).status==AddStatus::Duplicate);auto x=r.add(v4(8),8,false,b,3);CHECK(x.status==AddStatus::Complete);r.release_completed(x.handle);CHECK(r.add(v6(),0,true,a,4).status==AddStatus::Pending);CHECK(r.add(v6(),0,false,a,5).status==AddStatus::Rejected);}
void limits_and_expiry(){auto c=cfg();c.max_contexts=1;c.max_datagram_size=64;c.max_memory_bytes=4096;IpReassembler r(c);std::array<std::byte,8>a{};CHECK(r.add(v4(20),1,false,a,100).status==AddStatus::Invalid);CHECK(r.add(v4(20),0,true,std::span<const std::byte>(a.data(),7),100).status==AddStatus::Invalid);CHECK(r.add(v4(20),0,true,a,100).status==AddStatus::Pending);CHECK(r.add(v4(21),0,true,a,101).status==AddStatus::ResourceLimit);CHECK(r.expire(199)==0);CHECK(r.expire(200)==1);CHECK(r.add(v4(21),0,true,a,201).status==AddStatus::Pending);}
void fragment_and_final_length_limits(){auto c=cfg();c.max_fragments_per_datagram=2;IpReassembler r(c);std::array<std::byte,8>a{};CHECK(r.add(v4(30),0,true,a,1).status==AddStatus::Pending);CHECK(r.add(v4(30),16,true,a,2).status==AddStatus::Pending);CHECK(r.add(v4(30),8,true,a,3).status==AddStatus::ResourceLimit);CHECK(r.active_contexts()==0);IpReassembler r2(cfg());CHECK(r2.add(v4(31),0,true,a,1).status==AddStatus::Pending);CHECK(r2.add(v4(31),16,false,a,2).status==AddStatus::Pending);CHECK(r2.add(v4(31),8,false,a,3).status==AddStatus::Rejected);}
void ipv6_complete_and_budget(){IpReassembler r(cfg());std::array<std::byte,8>a{};CHECK(r.add(v6(50),0,true,a,1).status==AddStatus::Pending);auto x=r.add(v6(50),8,false,a,2);CHECK(x.status==AddStatus::Complete&&x.length==16);r.release_completed(x.handle);auto c=cfg();c.max_memory_bytes=1;bool threw=false;try{IpReassembler bad(c);}catch(...){threw=true;}CHECK(threw);}

void ipv4_overlap_conflict() {
  IpReassembler r(cfg());
  std::array<std::byte, 16> first{};
  std::array<std::byte, 8> overlap{};
  CHECK(r.add(v4(77), 0, true, first, 1).status == AddStatus::Pending);
  CHECK(r.add(v4(77), 8, false, overlap, 2).status == AddStatus::Rejected);
  CHECK(r.active_contexts() == 0);
}

void fragment_limit_128() {
  auto c = cfg();
  c.max_contexts = 2;
  c.max_datagram_size = 2048;
  c.max_fragments_per_datagram = 128;
  c.max_memory_bytes = 65536;
  IpReassembler r(c);
  std::array<std::byte, 8> fragment{};
  for (std::uint32_t index = 0; index < 128; ++index) {
    CHECK(r.add(v4(99), index * 8, true, fragment, index + 1).status ==
          AddStatus::Pending);
  }
  CHECK(r.add(v4(99), 128 * 8, false, fragment, 129).status ==
        AddStatus::ResourceLimit);
  CHECK(r.active_contexts() == 0);
}
}
int main(){ownership_and_out_of_order();duplicates_and_v6_overlap();limits_and_expiry();fragment_and_final_length_limits();ipv6_complete_and_budget();ipv4_overlap_conflict();fragment_limit_128();return 0;}
