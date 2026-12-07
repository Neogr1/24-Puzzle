#pragma once
#include "zero_aware.hpp"
#include "component_rank.hpp"
#include "component_codec.hpp"
#include <memory>
#include <numeric>
namespace p24 {
// Preserve the original rank bitset as a cheap gate: the expensive layout
// and permutation calculation is only needed for ranks with an override.
class ComponentSupplement {
    std::shared_ptr<const ComponentRank> index;
    std::vector<U64> marked;
    ComponentCodec codec;
    unsigned width;
    static unsigned choose_width(const ZeroAware& z,const std::vector<uint8_t>& base,uint64_t slots){
        std::array<uint64_t,128> hist{};
        for(U64 e:z.records){size_t r=e>>33;if(r>=base.size())throw std::logic_error("component rank out of range");int d=int(uint8_t(e))-base[r];if(d<=0||(d&1))throw std::logic_error("component residual");++hist.at(d/2);}
        uint64_t best=UINT64_MAX;unsigned wbest=0;
        for(unsigned w=2;w<=4;++w){uint64_t bytes=(slots*w+7)/8+1+8*std::accumulate(hist.begin()+((1u<<w)-1),hist.end(),uint64_t(0));if(bytes<best){best=bytes;wbest=w;}}
        return wbest;
    }
    ComponentSupplement(ZeroAware&& z,const std::vector<uint8_t>& base,int k,std::shared_ptr<const ComponentRank> idx,unsigned w)
      :index(std::move(idx)),marked(std::move(z.marked)),codec(index->slots(),w),width(w){
        if(marked.size()!=(base.size()+63)/64)throw std::logic_error("component marked size");
        uint64_t previous=UINT64_MAX,id=0;
        for(U64 e:z.records){uint32_t r=e>>33,mask=(e>>8)&0x1ffffffu;
            if(r>=base.size()||!mask||!(marked[r>>6]&(U64(1)<<(r&63))))throw std::logic_error("invalid component record");
            if(r!=previous){id=component_unrank(r,k);previous=r;}
            uint32_t actual=0;auto slot=index->slot(id,std::countr_zero(mask),&actual);
            if(ComponentRank::absent(slot)||actual!=mask)throw std::logic_error("component mask mismatch");
            codec.set(slot,(int(uint8_t(e))-base[r])/2);
        }
        codec.seal();
        std::vector<U64>().swap(z.records);std::vector<uint32_t>().swap(z.blocks);
    }
    ComponentSupplement(ComponentCodec&& c,std::shared_ptr<const ComponentRank> idx):index(std::move(idx)),codec(std::move(c)),width(codec.bits()){}
public:
    static ComponentSupplement load(const std::filesystem::path& path,const std::vector<uint8_t>& base,const std::vector<int>& group,std::shared_ptr<const ComponentRank> idx){
        if(!idx)throw std::invalid_argument("missing component index");
        uint64_t h=14695981039346656037ULL;for(auto v:base){h^=v;h*=1099511628211ULL;}
        std::ifstream in(path,std::ios::binary);if(!in)throw std::runtime_error("missing component archive: "+path.string());
        auto c=ComponentCodec::read(in,ZeroAware::signature(group),h,idx->slots());
        return ComponentSupplement(std::move(c),std::move(idx));
    }
    static ComponentSupplement build(ZeroAware&& z,const std::vector<uint8_t>& base,int k,std::shared_ptr<const ComponentRank> idx){
        if(!idx||z.direct_enabled)throw std::invalid_argument("component supplement requires original sparse records");
        unsigned w=choose_width(z,base,idx->slots());return ComponentSupplement(std::move(z),base,k,std::move(idx),w);
    }
    int lookup(uint32_t rank,U64 id,int blank,int base)const{
        if(!marked.empty()&&!(marked[rank>>6]&(U64(1)<<(rank&63))))return base;
        auto slot=index->slot(id,blank);
        return ComponentRank::absent(slot)?base:base+2*int(codec.get(slot));
    }
    size_t bytes()const{return marked.capacity()*sizeof(U64)+codec.bytes();}
    unsigned bits()const{return width;}
};
}
