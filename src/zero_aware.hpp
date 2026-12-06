#pragma once
#include "puzzle.hpp"
#include "progress.hpp"
#include "zero_direct.hpp"
#include <filesystem>
#include <fstream>
#include <zlib.h>

namespace p24 {
// Exact sparse supplement. Only blank components with distance > the
// blank-independent minimum are recorded.
// Record: rank (31 bits), reachable blank mask (25 bits), distance (8 bits).
struct ZeroAware {
    std::vector<U64> records, marked;
    // Each 256-rank block points to its first sorted override record.
    static constexpr unsigned BLOCK_SHIFT=8;
    std::vector<uint32_t> blocks;
    DirectOverrides direct;
    bool direct_enabled=false;
    static U64 record(uint32_t rank,uint32_t component,uint8_t distance){
        return (U64(rank)<<33)|(U64(component)<<8)|distance;
    }
    static U64 signature(const std::vector<int>& tiles){
        U64 id=0;for(int t:tiles)id=(id<<5)|t;return id;
    }
    void index(size_t n){
        marked.assign((n+63)/64,0);
        if(records.size()>UINT32_MAX)throw std::runtime_error("too many zero-aware records");
        blocks.assign(((n+(1u<<BLOCK_SHIFT)-1)>>BLOCK_SHIFT)+1,0);
        for(U64 e:records){
            size_t i=e>>33;
            if(i>=n||!(e>>8&0x1ffffff)||uint8_t(e)==255)throw std::runtime_error("invalid zero-aware record");
            marked[i/64]|=U64(1)<<(i%64);
            ++blocks[(i>>BLOCK_SHIFT)+1];
        }
        for(size_t i=1;i<blocks.size();++i)blocks[i]+=blocks[i-1];
    }
    void enable_direct(const std::vector<uint8_t>& base){
        if(direct_enabled)return;
        if(marked.size()!=(base.size()+63)/64)throw std::runtime_error("direct base size mismatch");
        direct.build(records,marked,base);
        direct_enabled=true;
        std::vector<U64>().swap(records);
        std::vector<uint32_t>().swap(blocks);
    }
    int lookup(uint32_t rank,int blank,int base) const {
        if(direct_enabled)return direct.lookup(marked,rank,blank,base);
        if(marked.empty()||!(marked[rank/64]&(U64(1)<<(rank%64))))return base;
        size_t block=rank>>BLOCK_SHIFT;
        auto end=records.begin()+blocks[block+1];
        auto it=std::lower_bound(records.begin()+blocks[block],end,U64(rank)<<33);
        for(;it!=end&&(*it>>33)==rank;++it)
            if((*it>>(8+blank))&1)return uint8_t(*it);
        return base;
    }
    void write(const std::filesystem::path& path,size_t n,const std::vector<int>& tiles) const {
        auto tmp=path.string()+".tmp";
        gzFile f=gzopen(tmp.c_str(),"wb9");if(!f)throw std::runtime_error("cannot write zero-aware file");
        auto word=[&](U64 v){
            unsigned char b[8];for(int i=0;i<8;++i)b[i]=v>>(8*i);
            if(gzwrite(f,b,8)!=8)throw std::runtime_error("zero-aware write failed");
        };
        try{word(0x3157415a343250ULL);word(n);word(signature(tiles));word(records.size());for(U64 r:records)word(r);}
        catch(...){gzclose(f);throw;}
        if(gzclose(f)!=Z_OK)throw std::runtime_error("zero-aware close failed");
        std::filesystem::rename(tmp,path);
    }
    static ZeroAware read(const std::filesystem::path& path,size_t n,const std::vector<int>& tiles,bool loading=false){
        if(loading)progress("loading","zero_read");
        gzFile f=gzopen(path.string().c_str(),"rb");
        if(!f)throw std::runtime_error("missing zero-aware file: "+path.string());
        ZeroAware z;
        auto word=[&](){
            unsigned char b[8];if(gzread(f,b,8)!=8)throw std::runtime_error("truncated zero-aware file");
            U64 v=0;for(int i=0;i<8;++i)v|=U64(b[i])<<(8*i);return v;
        };
        try{
            if(word()!=0x3157415a343250ULL||word()!=n||word()!=signature(tiles))throw std::runtime_error("bad zero-aware header");
            U64 count=word();if(count>n*25)throw std::runtime_error("bad zero-aware count");
            z.records.resize(count);for(auto& r:z.records)r=word();
            unsigned char tail;if(gzread(f,&tail,1)!=0||!std::is_sorted(z.records.begin(),z.records.end()))throw std::runtime_error("bad zero-aware payload");
        }catch(...){gzclose(f);throw;}
        if(gzclose(f)!=Z_OK)throw std::runtime_error("bad zero-aware gzip");
        if(loading)progress("loading","zero_index");
        z.index(n);return z;
    }
};
}
