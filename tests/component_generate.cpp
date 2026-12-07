#include "compact_generate.hpp"
#include "component_rank.hpp"
#include "component_codec.hpp"
#include <random>
#include <sstream>
using namespace p24;
static uint64_t fingerprint(const std::vector<uint8_t>& base){uint64_t h=14695981039346656037ULL;for(auto v:base){h^=v;h*=1099511628211ULL;}return h;}
static int lookup(const ComponentRank& idx,const ComponentCodec& codec,const std::vector<uint8_t>& base,U64 id,int k,int blank){
    auto s=idx.slot(id,blank);return base[rank(id,k)]+(ComponentRank::absent(s)?0:2*int(codec.get(s)));
}
static std::vector<uint8_t> build(const std::vector<int>& group,const ComponentRank& idx,ComponentCodec& codec){
    uint64_t expanded=0,overrides=0;auto base=generate_compact(group,nullptr,[&](U64 id,uint32_t mask,uint8_t b,uint8_t d){
        if(!mask||d<=b||((d-b)&1))throw std::logic_error("invalid streamed residual");
        auto slot=idx.slot(id,std::countr_zero(mask));
        if(ComponentRank::absent(slot))throw std::logic_error("streamed connected override");
        codec.set(slot,(d-b)/2);++overrides;
        if(codec.escapes()>64000000)throw std::runtime_error("escape storage safety limit");
    },true,&expanded);
    if(expanded!=idx.abstract_count())throw std::logic_error("abstract state coverage mismatch");
    codec.seal();std::cerr<<"expanded="<<expanded<<" overrides="<<overrides<<" escapes="<<codec.escapes()<<" codec_bytes="<<codec.bytes()<<" base_bytes="<<base.size()<<'\n';return base;
}
static void test(){
    for(auto group:{std::vector<int>{0,1,5},std::vector<int>{0,1,5,6}}){
        int k=group.size();ComponentRank idx(k);ComponentCodec codec(idx.slots(),2);
        auto base=build(group,idx,codec);ZeroAware original;auto reference=generate(group,&original);if(base!=reference)throw std::logic_error("stream base mismatch");
        uint64_t checks=0;
        for(uint64_t r=0;r<base.size();++r){U64 id=component_unrank(uint32_t(r),k);uint32_t occ=0;for(int j=0;j<k;++j)occ|=1u<<((id>>(5*j))&31);
            for(int z=0;z<25;++z)if(!(occ&(1u<<z))){if(lookup(idx,codec,base,id,k,z)!=original.lookup(r,z,base[r]))throw std::logic_error("stream override mismatch");++checks;}
        }
        if(checks!=entries(k)*(25-k))throw std::logic_error("test query coverage");
        auto sig=ZeroAware::signature(group),fp=fingerprint(base);std::ostringstream out(std::ios::binary);codec.write(out,sig,fp);std::istringstream in(out.str(),std::ios::binary);auto restored=ComponentCodec::read(in,sig,fp,idx.slots());if(!codec.same_encoding(restored))throw std::logic_error("stream archive mismatch");
        auto path=std::filesystem::temp_directory_path()/("p24-component-test-"+std::to_string(k)+".bin");
        {std::ofstream file(path,std::ios::binary);codec.write(file,sig,fp);}
        auto runtime=ComponentSupplement::load(path,base,group,std::make_shared<ComponentRank>(k));std::filesystem::remove(path);
        for(uint32_t r=0;r<base.size();++r){U64 id=component_unrank(r,k);uint32_t occ=0;for(int j=0;j<k;++j)occ|=1u<<((id>>(5*j))&31);for(int z=0;z<25;++z)if(!(occ&(1u<<z))&&runtime.lookup(r,id,z,base[r])!=original.lookup(r,z,base[r]))throw std::logic_error("runtime archive mismatch");}
        std::cout<<"PASS tiles="<<k<<" exact_queries="<<checks<<'\n';
    }
}
static void bellman(const std::vector<int>& group,const ComponentRank& idx,const ComponentCodec& codec,const std::vector<uint8_t>& base){
    int k=group.size();ComponentLayouts layouts(k);std::mt19937_64 rng(241208);U64 root=ZeroAware::signature(group);uint64_t checked=0;
    for(int i=0;i<100000;++i){
        U64 id=i==0?root:component_unrank(uint32_t(rng()%base.size()),k);uint32_t occ=0;unsigned pos[7]{};
        for(int j=0;j<k;++j){pos[j]=(id>>(5*j))&31;occ|=1u<<pos[j];}
        int z=24;if(i)do{z=rng()%25;}while(occ&(1u<<z));
        const auto& lay=layouts.at(occ);uint32_t blanks=lay.masks[std::countr_zero(unsigned(lay.bits[z]))];
        int d=lookup(idx,codec,base,id,k,z),best=1000;
        if(id==root&&(blanks&(1u<<24))){if(d!=0)throw std::logic_error("goal value");++checked;continue;}
        if(d<=0)throw std::logic_error("spurious zero distance");
        for(int j=0;j<k;++j)for(int m=0;m<4;++m){int p=neighbor(pos[j],m);if(p<0||!(blanks&(1u<<p)))continue;U64 child=(id&~(U64(31)<<(5*j)))|(U64(p)<<(5*j));best=std::min(best,1+lookup(idx,codec,base,child,k,pos[j]));}
        if(best!=d)throw std::logic_error("Bellman sample mismatch");
        ++checked;
    }
    std::cout<<"PASS Bellman samples="<<checked<<'\n';
}
int main(int argc,char**argv){try{
    if(argc==2&&std::string(argv[1])=="--test"){test();return 0;}
    if(argc!=5||std::string(argv[1])!="--generate")throw std::invalid_argument("usage: component_generate --test | --generate PARTITION GROUP ROOT");
    auto groups=partition(argv[2]);int g=std::stoi(argv[3]);if(g<0||g>=int(groups.size()))throw std::invalid_argument("group index");
    const auto& group=groups[g];int k=group.size();ComponentRank idx(k);ComponentCodec codec(idx.slots(),2);
    auto dir=fs::path(argv[4])/argv[2];fs::create_directories(dir);auto path=dir/(group_name(group)+".bin");
    auto supplement=path.string()+".component";if(fs::exists(path)||fs::exists(supplement))throw std::runtime_error("output already exists");
    auto base=build(group,idx,codec);bellman(group,idx,codec,base);
    auto sig=ZeroAware::signature(group),fp=fingerprint(base);
    {std::ofstream out(supplement+".tmp",std::ios::binary);codec.write(out,sig,fp);out.close();if(!out)throw std::runtime_error("archive close failed");}
    {std::ifstream in(supplement+".tmp",std::ios::binary);auto restored=ComponentCodec::read(in,sig,fp,idx.slots());if(!codec.same_encoding(restored))throw std::logic_error("archive roundtrip mismatch");}
    write_pdb(path,base);fs::rename(supplement+".tmp",supplement);std::cout<<"PASS generated base and component archive "<<supplement<<'\n';return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
