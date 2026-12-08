#pragma once
#include <cstddef>
#include <cstdint>
#include <stdexcept>
namespace p24 {
template<unsigned IdBits=25> struct DenseIndex {
    static_assert(IdBits==25||IdBits==26);
    static constexpr uint32_t none=UINT32_MAX,mask=(1u<<IdBits)-1;
    static constexpr size_t max_cap=IdBits==25?32000000:48000000;
    static size_t slots(size_t cap){if(cap<5||cap>max_cap)throw std::invalid_argument("dense index cap");return cap+cap/2+1;}
    static size_t home(size_t hash,size_t n){return size_t((uint64_t(uint32_t(hash))*n)>>32);}
    static uint32_t tag(size_t hash){return uint32_t(uint64_t(hash)>>(32+IdBits))<<IdBits;}
    static uint32_t encode(uint32_t id,size_t hash){return id|tag(hash);}
    static uint32_t decode(uint32_t v){return v==none?none:v&mask;}
    static bool match(uint32_t v,size_t hash){return (v&~mask)==tag(hash);}
    static size_t next(size_t i,size_t n){return ++i==n?0:i;}
};
using DenseIndex32=DenseIndex<25>;
}
