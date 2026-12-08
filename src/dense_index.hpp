#pragma once
#include <cstddef>
#include <cstdint>
#include <stdexcept>
namespace p24 {
struct DenseIndex32 {
    static constexpr uint32_t none=UINT32_MAX,mask=(1u<<25)-1;
    static size_t slots(size_t cap){if(cap<5||cap>32000000)throw std::invalid_argument("dense index cap");return cap+cap/2+1;}
    static size_t home(size_t hash,size_t n){return size_t((uint64_t(uint32_t(hash))*n)>>32);}
    static uint32_t tag(size_t hash){return uint32_t(uint64_t(hash)>>57)<<25;}
    static uint32_t encode(uint32_t id,size_t hash){return id|tag(hash);}
    static uint32_t decode(uint32_t v){return v==none?none:v&mask;}
    static bool match(uint32_t v,size_t hash){return (v&~mask)==tag(hash);}
    static size_t next(size_t i,size_t n){return ++i==n?0:i;}
};
}
