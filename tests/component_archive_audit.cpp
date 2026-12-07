#include "pdb.hpp"
#include "component_rank.hpp"
#include "component_codec.hpp"
#include <chrono>
#include <random>
#include <numeric>
using namespace p24;
using Clock=std::chrono::steady_clock;
struct Query{U64 id;uint32_t rank;int blank,base,expected;};
int main(int argc,char** argv){try{
    if(argc!=4)throw std::invalid_argument("usage: component_archive_audit ROOT GROUP SAMPLES");
    int g=std::stoi(argv[2]),samples=std::stoi(argv[3]);auto groups=partition("6666");
    if(g<0||g>=int(groups.size())||samples<1)throw std::invalid_argument("group/sample range");
    const auto& tiles=groups[g];int k=tiles.size();
    auto path=fs::path(argv[1])/"6666"/(group_name(tiles)+".bin");
    auto base=read_pdb(path,entries(k),tiles);auto z=ZeroAware::read(path.string()+".zero.gz",base.size(),tiles);
    ComponentRank index(k);std::array<uint64_t,128> hist{};
    uint64_t previous_rank=UINT64_MAX;uint32_t mask_seen=0;U64 id=0;uint32_t occupied=0;
    auto decode=[&](U64 e){
        uint32_t r=e>>33,mask=(e>>8)&0x1ffffffu;int delta=int(uint8_t(e))-int(base[r]);
        if(delta<=0||(delta&1)||!mask)throw std::logic_error("bad residual record");
        return std::tuple{r,mask,unsigned(delta/2)};
    };
    for(U64 e:z.records){auto [r,mask,half]=decode(e);++hist.at(half);}
    std::cout<<"half_residual,count\n";for(size_t h=0;h<hist.size();++h)if(hist[h])std::cout<<h<<','<<hist[h]<<'\n';
    uint64_t best=UINT64_MAX;unsigned width=0;
    for(unsigned w=2;w<=4;++w){
        uint64_t escapes=std::accumulate(hist.begin()+((1u<<w)-1),hist.end(),uint64_t(0));
        uint64_t size=(index.slots()*w+7)/8+1+8*escapes;
        std::cerr<<"width="<<w<<" escapes="<<escapes<<" projected_payload_bytes="<<size<<'\n';
        if(size<best){best=size;width=w;}
    }
    ComponentCodec codec(index.slots(),width);
    auto start=Clock::now();size_t checked=0;
    // Validate every source record's component exactly, not just one sample blank.
    for(U64 e:z.records){
        auto [r,mask,half]=decode(e);
        if(r!=previous_rank){previous_rank=r;mask_seen=0;id=component_unrank(r,k);if(rank(id,k)!=r)throw std::logic_error("unrank mismatch");occupied=0;for(int j=0;j<k;++j)occupied|=1u<<((id>>(5*j))&31);}
        if((mask&occupied)||(mask&mask_seen))throw std::logic_error("overlapping component masks");
        mask_seen|=mask;auto slot=index.slot(id,std::countr_zero(mask));
        if(ComponentRank::absent(slot))throw std::logic_error("override on connected layout");
        uint32_t actual=0;for(uint32_t free=((1u<<25)-1)^occupied;free;free&=free-1){int p=std::countr_zero(free);if(index.slot(id,p)==slot)actual|=1u<<p;}
        if(actual!=mask)throw std::logic_error("component mask mismatch");
        codec.set(slot,half);++checked;
    }
    codec.seal();double convert=std::chrono::duration<double>(Clock::now()-start).count();
    // All nonzero records must survive exact decoding. Other slots are initialized zero.
    start=Clock::now();for(U64 e:z.records){auto [r,mask,half]=decode(e);if(codec.get(index.slot(component_unrank(r,k),std::countr_zero(mask)))!=half)throw std::logic_error("record roundtrip mismatch");}
    double verify=std::chrono::duration<double>(Clock::now()-start).count();
    std::mt19937_64 rng(240801+g);std::vector<Query> uniform,marked;uniform.reserve(samples);marked.reserve(samples);
    for(int i=0;i<samples;++i){
        uint32_t r=uint32_t(rng()%base.size());U64 key=component_unrank(r,k);uint32_t occ=0;
        for(int j=0;j<k;++j)occ|=1u<<((key>>(5*j))&31);
        int blank;do{blank=rng()%25;}while(occ&(1u<<blank));
        uniform.push_back({key,r,blank,base[r],z.lookup(r,blank,base[r])});
        U64 e=z.records.at(rng()%z.records.size());auto [rr,mask,half]=decode(e);int p=std::countr_zero(mask);
        marked.push_back({component_unrank(rr,k),rr,p,base[rr],int(base[rr])+2*int(half)});
    }
    z.enable_direct(base);
    size_t direct_bytes=z.marked.capacity()*sizeof(U64)+(z.direct.prefix.capacity()+z.direct.first.capacity()+z.direct.extra.capacity())*sizeof(uint32_t);
    std::cerr<<"group="<<g<<" records="<<checked<<" width="<<width<<" escapes="<<codec.escapes()<<" codec_bytes="<<codec.bytes()<<" shared_metadata_bytes="<<index.metadata_bytes()<<" direct_bytes="<<direct_bytes<<" conversion_seconds="<<convert<<" verification_seconds="<<verify<<'\n';
    auto compressed=[&](const Query& q){auto s=index.slot(q.id,q.blank);return ComponentRank::absent(s)?q.base:q.base+2*int(codec.get(s));};
    auto gated=[&](const Query& q){return (z.marked[q.rank>>6]&(U64(1)<<(q.rank&63)))?compressed(q):q.base;};
    for(auto cohort:{&uniform,&marked}){
        for(auto& q:*cohort)if(compressed(q)!=q.expected||gated(q)!=q.expected||z.lookup(q.rank,q.blank,q.base)!=q.expected)throw std::logic_error("sample lookup mismatch");
        for(int repeat=0;repeat<3;++repeat)for(int order=0;order<3;++order){
            int mode=(repeat+order)%3;uint64_t sum=0;auto t=Clock::now();
            for(auto& q:*cohort)sum+=mode==2?gated(q):mode==1?compressed(q):z.lookup(q.rank,q.blank,q.base);
            double seconds=std::chrono::duration<double>(Clock::now()-t).count();
            std::cerr<<"cohort="<<(cohort==&uniform?"uniform":"marked")<<" mode="<<(mode==2?"gated":mode==1?"codec":"direct")<<" repeat="<<repeat<<" samples="<<cohort->size()<<" seconds="<<seconds<<" checksum="<<sum<<'\n';
        }
    }
    std::cerr<<"PASS all override records and sampled lookups\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
