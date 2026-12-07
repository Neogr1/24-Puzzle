#pragma once
#include <array>
#include <algorithm>
#include <bit>
#include <cstdint>
#include <stdexcept>
#include <vector>
namespace p24 {
// Invert the existing mixed-radix lexicographic rank, including unsigned ranks.
inline uint64_t component_unrank(uint32_t rank,int k){
    if(k<1||k>7)throw std::invalid_argument("unrank k");
    std::array<unsigned,7> digits{};
    for(int i=k-1;i>=0;--i){digits[i]=rank%unsigned(25-i);rank/=unsigned(25-i);}
    if(rank)throw std::invalid_argument("rank out of range");
    uint32_t free=(1u<<25)-1;uint64_t id=0;
    for(int i=0;i<k;++i){uint32_t f=free;for(unsigned j=0;j<digits[i];++j)f&=f-1;unsigned p=std::countr_zero(f);free^=1u<<p;id=(id<<5)|p;}
    return id;
}
// Dense small residuals + sorted exact sparse escapes. Default zero means base.
class ComponentCodec {
    uint64_t count;unsigned width,escape;
    std::vector<uint8_t> data;
    std::vector<uint64_t> overflow;
    bool sealed=false;
    unsigned code(uint64_t s)const{
        if(s>=count)throw std::out_of_range("component slot");
        uint64_t bit=s*width,off=bit/8;unsigned shift=bit%8;
        unsigned word=unsigned(data[off])|(unsigned(data[off+1])<<8);
        return (word>>shift)&escape;
    }
public:
    ComponentCodec(uint64_t n,unsigned w):count(n),width(w),escape(0){
        if(w<2||w>4||n>(UINT64_MAX-7)/w)throw std::invalid_argument("component width/count");
        escape=(1u<<w)-1;data.resize((n*w+7)/8+1);
    }
    void set(uint64_t s,unsigned half){
        if(sealed||!half||half>127||code(s))throw std::logic_error("invalid or duplicate override");
        unsigned c=std::min(half,escape);uint64_t bit=s*width,off=bit/8;unsigned shift=bit%8;
        unsigned word=c<<shift;data[off]|=uint8_t(word);data[off+1]|=uint8_t(word>>8);
        if(c==escape)overflow.push_back((s<<8)|half);
    }
    void seal(){std::sort(overflow.begin(),overflow.end());overflow.shrink_to_fit();sealed=true;}
    unsigned get(uint64_t s)const{
        if(!sealed)throw std::logic_error("codec not sealed");
        unsigned c=code(s);if(c!=escape)return c;
        auto it=std::lower_bound(overflow.begin(),overflow.end(),s<<8);
        if(it==overflow.end()||(*it>>8)!=s)throw std::logic_error("missing escape");
        return unsigned(*it&255);
    }
    size_t bytes()const{return data.capacity()+overflow.capacity()*sizeof(uint64_t);}
    size_t escapes()const{return overflow.size();}
};
}
