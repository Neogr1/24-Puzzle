#pragma once
#include <bit>
#include <cstdint>
#include <cstddef>
#include <vector>
#include <stdexcept>
namespace p24 {
class RankKeep {
    size_t n; std::vector<uint64_t> bits; std::vector<uint32_t> prefix;
public:
    explicit RankKeep(size_t count):n(count),bits((count+63)/64,0) {if(count>48000000)throw std::invalid_argument("rank keep cap");}
    bool has(size_t i)const{return (bits[i/64]>>(i%64))&1;}
    void mark(size_t i){bits[i/64]|=uint64_t(1)<<(i%64);}
    uint32_t seal(){prefix.resize(bits.size()+1);for(size_t i=0;i<bits.size();++i)prefix[i+1]=prefix[i]+std::popcount(bits[i]);return prefix.back();}
    uint32_t rank(size_t i)const{if(i>=n||!has(i)||prefix.empty())throw std::logic_error("unmarked rank");return prefix[i/64]+std::popcount(bits[i/64]&((uint64_t(1)<<(i%64))-1));}
    size_t bytes()const{return bits.size()*sizeof(uint64_t)+prefix.size()*sizeof(uint32_t);}
};
}
