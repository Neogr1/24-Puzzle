#pragma once
#include <algorithm>
#include <bit>
#include <cstdint>
#include <stdexcept>
#include <vector>
namespace p24 {
// Direct lookup of singleton overrides; only multi-component ranks need a second array.
// Absolute distance parity is reconstructed from the base PDB and verified at load.
struct DirectOverrides {
    static constexpr uint32_t INDIRECT=0x80000000u;
    std::vector<uint32_t> prefix, first, extra;
    void build(const std::vector<uint64_t>& records,const std::vector<uint64_t>& marked,const std::vector<uint8_t>& base){
        prefix.assign(marked.size()+1,0);
        for(size_t i=0;i<marked.size();++i)prefix[i+1]=prefix[i]+std::popcount(marked[i]);
        first.clear();extra.clear();first.reserve(prefix.back());
        for(size_t i=0;i<records.size();){
            uint32_t rank=records[i]>>33;size_t end=i+1;
            while(end<records.size()&&(records[end]>>33)==rank)++end;
            auto encode=[&](uint64_t e){uint32_t mask=(e>>8)&0x1ffffffu;unsigned d=uint8_t(e);
                if(rank>=base.size()||d<=base[rank]||((d^base[rank])&1)||!mask||d==255)throw std::runtime_error("invalid direct override");
                return mask|((d>>1)<<25);};
            uint32_t initial=encode(records[i]);
            if(end==i+1&&!(initial&INDIRECT))first.push_back(initial);
            else{
                if(extra.size()+end-i+1>=INDIRECT)throw std::runtime_error("direct index overflow");
                first.push_back(INDIRECT|uint32_t(extra.size()));extra.push_back(uint32_t(end-i));
                for(size_t j=i;j<end;++j)extra.push_back(encode(records[j]));
            }
            i=end;
        }
        if(first.size()!=prefix.back())throw std::runtime_error("direct index mismatch");
        extra.shrink_to_fit();
    }
    int lookup(const std::vector<uint64_t>& marked,uint32_t rank,int blank,int base)const{
        size_t word=rank>>6;uint64_t bit=uint64_t(1)<<(rank&63),mask=marked[word];
        if(!(mask&bit))return base;
        uint32_t ordinal=prefix[word]+std::popcount(mask&(bit-1));
        uint32_t e=first[ordinal],b=1u<<blank;
        if(!(e&INDIRECT))return e&b?int((e>>25)*2)+(base&1):base;
        uint32_t i=e&~INDIRECT,end=i+1+extra[i];
        for(++i;i<end;++i){e=extra[i];if(e&b)return int((e>>25)*2)+(base&1);}
        return base;
    }
};
}
