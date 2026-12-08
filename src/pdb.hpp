#pragma once
#include "puzzle.hpp"
#include "progress.hpp"
#include "rank_six.hpp"
#include "zero_aware.hpp"
#include "component_supplement.hpp"
#include "dynamic_cover.hpp"
#include "fast_line_fusion.hpp"
#include "dual_pdb.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <zlib.h>
namespace p24 {
namespace fs=std::filesystem;
inline std::vector<uint8_t> read_pdb(const fs::path& p,size_t n,const std::vector<int>& tiles,bool force_archive=false){
 progress("loading","base_read");
 std::vector<uint8_t> d(n);
 if(!force_archive&&fs::exists(p)){std::ifstream in(p,std::ios::binary);if(!in.read(reinterpret_cast<char*>(d.data()),n)||in.peek()!=EOF)throw std::runtime_error("bad PDB length: "+p.string());}
 else {
  auto gzpath=p.string()+".gz";gzFile f=gzopen(gzpath.c_str(),"rb");if(!f)throw std::runtime_error("missing PDB: "+p.string());
  std::vector<uint8_t> bytes;std::array<uint8_t,65536> buffer{};int got;
  while((got=gzread(f,buffer.data(),buffer.size()))>0){if(bytes.size()+got>n+12){gzclose(f);throw std::runtime_error("oversized PDB archive");}bytes.insert(bytes.end(),buffer.begin(),buffer.begin()+got);}
  int status=gzclose(f);if(got<0||status!=Z_OK)throw std::runtime_error("bad gzip PDB");
  if(bytes.size()==n && (bytes.size()<12 || std::string(bytes.begin(),bytes.begin()+4)!="P24D")){d=std::move(bytes);}
  else {
   if(bytes.size()<12||std::string(bytes.begin(),bytes.begin()+4)!="P24D")throw std::runtime_error("bad PDB header");
   int t=bytes[4],layout=bytes[5],w=bytes[6];size_t count=0;for(int i=0;i<4;i++)count|=size_t(bytes[8+i])<<(8*i);
   size_t stride=(n+7)/8;if(count!=n||t>1||layout>2||w<1||w>8||(layout==0&&w!=8))throw std::runtime_error("invalid PDB dimensions");
   size_t payload=layout==0?n:layout==1?(n*w+7)/8:stride*w;if(bytes.size()!=12+payload)throw std::runtime_error("bad PDB payload size");
   auto value=[&](size_t i){if(layout==0)return int(bytes[12+i]);if(layout==2){int v=0;for(int b=0;b<w;b++)v|=((bytes[12+b*stride+i/8]>>(i%8))&1)<<b;return v;}size_t bit=i*w,off=12+bit/8;int shift=bit%8,v=bytes[off]>>shift;if(shift+w>8)v|=int(bytes[off+1])<<(8-shift);return v&((1<<w)-1);};
   progress("loading","base_decode");
   if(!t){for(size_t i=0;i<n;i++)d[i]=value(i);}
   else {size_t i=0;auto visit=[&](auto&& self,size_t depth,uint32_t used,int md_sum)->void{if(depth==tiles.size()){int v=md_sum+2*value(i);if(v>=255)throw std::runtime_error("invalid reconstructed distance");d[i++]=v;return;}for(int pos=0;pos<N;pos++)if(!(used&(1u<<pos)))self(self,depth+1,used|(1u<<pos),md_sum+md(pos,tiles[depth]));};visit(visit,0,0,0);if(i!=n)throw std::runtime_error("bad PDB rank count");}
  }
 }
 if(std::find(d.begin(),d.end(),255)!=d.end())throw std::runtime_error("incomplete PDB");
 return d;
}
// Pack exact MD residuals in three bits; groups exceeding the range stay raw.
inline std::vector<uint8_t> pack_residual(const std::vector<uint8_t>& raw,const std::vector<int>& tiles,unsigned width=3){
    if(width!=3&&width!=4)throw std::invalid_argument("residual width must be 3 or 4");
    std::vector<uint8_t> packed((raw.size()*width+7)/8+1,0);size_t i=0;bool valid=true;
    auto visit=[&](auto&& self,size_t depth,uint32_t used,int distance)->void{
        if(!valid)return;
        if(depth==tiles.size()){
            int delta=int(raw[i])-distance;
            if(delta<0||(delta&1)||delta>2*int((1u<<width)-1)){valid=false;return;}
            size_t bit=i++*width,off=bit/8;unsigned shift=bit%8,v=unsigned(delta/2)<<shift;
            packed[off]|=v&255;if(shift+width>8)packed[off+1]|=v>>8;return;
        }
        for(int p=0;p<N;++p)if(!(used&(1u<<p)))self(self,depth+1,used|(1u<<p),distance+md(p,tiles[depth]));
    };
    visit(visit,0,0,0);if(!valid||i!=raw.size())return {};return packed;
}
struct Pdb {
 std::vector<std::vector<int>> groups;std::vector<std::vector<uint8_t>> tables;std::vector<bool> residual;std::vector<uint8_t> residual_width;bool packed_mode,zero_mode;int rank_mode;
 std::vector<ZeroAware> zero_tables;
 bool component_mode=false;
 std::shared_ptr<const ComponentRank> component_index;
 std::vector<ComponentSupplement> component_tables;
 Pdb(const std::string& name,const fs::path& root,bool packed=false,bool zero=false,bool direct=false,int ranking=0,bool component=false):packed_mode(packed),zero_mode(zero),rank_mode(ranking),component_mode(component){
    if(component_mode){if(!zero_mode||direct||(name!="6666"&&name!="7656"))throw std::invalid_argument("component-zero requires 6666 or 7656 zero-aware without zero-direct");component_index=std::make_shared<ComponentRank>(6);}
    std::array<std::shared_ptr<const ComponentRank>,8> indices{};if(component_mode)indices[6]=component_index;
    groups=partition(name);if(zero_mode&&!component_mode&&std::any_of(groups.begin(),groups.end(),[](const auto& g){return g.size()>6;}))throw std::invalid_argument("seven-tile zero-aware archive not supported");for(auto& g:groups){if(progress_enabled)progress_group=name+" / "+group_name(g);auto p=root/name/(group_name(g)+".bin");auto d=read_pdb(p,entries(g.size()),g);U64 id=0;for(int t:g)id=(id<<5)|t;if(d[rank(id,g.size())]!=0)throw std::runtime_error("bad goal PDB value");
      if(zero_mode&&component_mode&&g.size()==7){
        if(!indices[7])indices[7]=std::make_shared<ComponentRank>(7);
        component_tables.push_back(ComponentSupplement::load(p.string()+".component",d,g,indices[7]));
        if(component_tables.back().lookup(rank(id,g.size()),id,BLANK,0)!=0)throw std::runtime_error("bad seven-tile component goal");
        std::cerr<<"component supplement bits="<<component_tables.back().bits()<<" bytes="<<component_tables.back().bytes()<<'\n';
      }else if(zero_mode){auto z=ZeroAware::read(p.string()+".zero.gz",d.size(),g,true);int base=z.lookup(rank(id,g.size()),BLANK,0);if(base!=0)throw std::runtime_error("bad zero-aware goal value");if(component_mode){progress("loading","component_index");if(!indices[g.size()])indices[g.size()]=std::make_shared<ComponentRank>(int(g.size()));component_tables.push_back(ComponentSupplement::build(std::move(z),d,int(g.size()),indices[g.size()]));std::cerr<<"component supplement bits="<<component_tables.back().bits()<<" bytes="<<component_tables.back().bytes()<<'\n';}else{if(direct){progress("loading","direct_index");z.enable_direct(d);}zero_tables.push_back(std::move(z));}}
      if(packed)progress("loading","pack_residual");
      unsigned width=3;auto encoded=packed?pack_residual(d,g,width):std::vector<uint8_t>{};if(packed&&encoded.empty()){width=4;encoded=pack_residual(d,g,width);}std::cerr<<"base group="<<group_name(g)<<" residual_bits="<<(encoded.empty()?0:width)<<" bytes="<<(encoded.empty()?d.size():encoded.size())<<'\n';residual.push_back(!encoded.empty());residual_width.push_back(encoded.empty()?0:uint8_t(width));tables.push_back(encoded.empty()?std::move(d):std::move(encoded));progress("loading","group_done");}
 }
 int lookup(size_t g,U64 id,int distance,int blank=BLANK)const{
    size_t i=rank_selected(id,groups[g].size(),rank_mode);const auto& table=tables[g];int base;
    if(!residual[g])base=table[i];else {unsigned width=residual_width[g];size_t bit=i*width,off=bit/8;unsigned word=unsigned(table[off])|(unsigned(table[off+1])<<8);base=distance+2*int((word>>(bit%8))&((1u<<width)-1));}
    return component_mode?component_tables[g].lookup(i,id,blank,base):zero_mode?zero_tables[g].lookup(i,blank,base):base;
 }
 int eval(const Board& pos)const{int h=0;for(size_t j=0;j<groups.size();j++){U64 id=0;int distance=0;for(int t:groups[j]){id=(id<<5)|pos[t];if(residual[j])distance+=md(t,pos[t]);}h+=lookup(j,id,distance,pos[BLANK]);}return h;}
};
struct Heuristic {
    std::vector<Pdb> pdbs;
    bool symmetry=true,lazy_partitions=false,fast_lines=false,dynamic_partitions=false;
    DynamicCover dynamic_cover;
    bool line_fusion=false,fusion_winners=false;
    p24fusion::FastFusion5 fusion;
    void configure_fusion(){
        if(!line_fusion)return;
        if(!symmetry||!fast_lines||dynamic_partitions||dual_mixed||pdbs.size()!=1||!pdbs[0].zero_mode||!pdbs[0].packed_mode||pdbs[0].groups!=partition("6666"))throw std::invalid_argument("line fusion requires packed symmetric zero-aware 6666 and fast lines");
        std::vector<uint32_t> masks;for(int s=0;s<2;++s)for(const auto& g:pdbs[0].groups){uint32_t m=0;for(int t:g)m|=1u<<(s?transpose(t):t);masks.push_back(m);}fusion.build(masks);
    }
    bool dual_mixed=false;
    std::vector<DualPartition> dual_partitions;
    void configure_dynamic(){
        if(!dynamic_partitions)return;
        if(!symmetry||pdbs.empty()||pdbs.size()>2)throw std::invalid_argument("dynamic partitions require symmetry and one or two six-tile partitions");
        std::vector<uint32_t> masks;
        for(const auto& p:pdbs){
            if(!p.zero_mode||p.groups.size()!=4)throw std::invalid_argument("dynamic partitions require zero-aware six-tile groups");
            for(int s=0;s<2;++s)for(const auto& g:p.groups){
                uint32_t mask=0;for(int t:g)mask|=1u<<(s?transpose(t):t);masks.push_back(mask);
            }
        }
        dynamic_cover.build(masks);
    }
    void configure_dual(){
        if(dynamic_partitions||pdbs.size()!=1||!pdbs[0].zero_mode||pdbs[0].groups.size()!=4)
            throw std::invalid_argument("dual mixed requires one zero-aware four-group partition and no dynamic partitions");
        dual_partitions.clear();const auto& p=pdbs[0];dual_partitions.emplace_back(p.groups);
        dual_partitions[0].prepare_correction(p.groups,[&](size_t g,U64 id,int d,int z){return p.lookup(g,id,d,z);});
    }
    int dual_mixed_bound(const Board& b)const{
        if(dual_partitions.size()!=1)throw std::logic_error("dual mixed not configured");
        const auto& p=pdbs[0];std::array<std::vector<DualResidual>,2> reg,rev;
        Board tr{};if(symmetry)for(int i=0;i<N;++i)tr[transpose(i)]=transpose(b[i]);
        int n=symmetry?2:1;
        for(int s=0;s<n;++s){
            const Board& a=s?tr:b;Board pos{};for(int i=0;i<N;++i)pos[a[i]]=i;
            auto original_mask=[&](uint32_t m){if(!s)return m;uint32_t result=0;while(m){int t=std::countr_zero(m);m&=m-1;result|=1u<<transpose(t);}return result;};
            for(size_t g=0;g<p.groups.size();++g){
                U64 id=0;int d=0;uint32_t mask=0;for(int t:p.groups[g]){id=(id<<5)|pos[t];d+=md(t,pos[t]);mask|=1u<<t;}
                reg[s].push_back({original_mask(mask),p.lookup(g,id,d,pos[BLANK])-d});
            }
            rev[s]=dual_partitions[0].residuals(a,pos[BLANK],p.groups,[&](size_t g,U64 id,int d,int z){return p.lookup(g,id,d,z);});
            for(auto& e:rev[s])e.tiles=original_mask(e.tiles);
        }
        int best=0;for(int i=0;i<n;++i)for(int j=0;j<n;++j)best=std::max(best,mixed_dual_residual(reg[i],rev[j]));
        return manhattan(b)+best;
    }
    int operator()(const Board& b)const{
        int h=line_conflict(b);if(dual_mixed)return std::max(h,dual_mixed_bound(b));if(pdbs.empty())return h;
        Board pos{},tr{};for(int i=0;i<N;i++){pos[b[i]]=i;tr[transpose(b[i])]=transpose(i);}
        if(line_fusion){
            const auto& p=pdbs[0];std::array<int,8> v{};size_t i=0;int m=manhattan(b);
            for(int s=0;s<2;++s){const auto& ps=s?tr:pos;for(size_t g=0;g<p.groups.size();++g){U64 id=0;int d=0;for(int t:p.groups[g]){id=(id<<5)|ps[t];d+=md(t,ps[t]);}v[i++]=p.lookup(g,id,d,ps[BLANK])-d;}}
            return m+fusion.residual(p24fusion::FastFusion5::encode(b),h-m,v);
        }
        if(dynamic_partitions){
            DynamicCover::Values values{};size_t index=0;
            for(const auto& p:pdbs)for(int s=0;s<2;++s){
                const auto& ps=s?tr:pos;
                for(size_t g=0;g<p.groups.size();++g){
                    U64 id=0;int distance=0;
                    for(int tile:p.groups[g]){id=(id<<5)|ps[tile];distance+=md(tile,ps[tile]);}
                    int d=p.lookup(g,id,distance,ps[BLANK]);
                    values[index++]=d-distance;
                }
            }
            return std::max(h,manhattan(b)+dynamic_cover.residual(values));
        }
        for(auto& p:pdbs){h=std::max(h,p.eval(pos));if(symmetry)h=std::max(h,p.eval(tr));}return h;
    }
};
inline std::vector<uint8_t> generate(const std::vector<int>& group,ZeroAware* extra=nullptr){
 if(extra)*extra=ZeroAware{};
 progress("preparing","allocate");
 const int k=group.size();if(k<1||k>6)throw std::invalid_argument("original generator supports 1..6 tiles");const uint32_t full=(1u<<N)-1;const size_t n=entries(k);uint32_t adj[N]{};for(int p=0;p<N;p++)for(int m=0;m<4;m++){int q=neighbor(p,m);if(q>=0)adj[p]|=1u<<q;}
 auto comp=[&](uint32_t free,uint32_t seed){uint32_t reached=seed,pending=seed;while(pending){int p=std::countr_zero(pending);pending&=pending-1;uint32_t add=adj[p]&free&~reached;reached|=add;pending|=add;}return reached;};
 std::vector<uint8_t> dist(n,255);std::vector<uint32_t> seen(n,0);U64 goal_id=0;uint32_t occ=0;for(int t:group){goal_id=(goal_id<<5)|t;occ|=1u<<t;}uint32_t c=comp(full^occ,1u<<BLANK),r=rank(goal_id,k);dist[r]=0;seen[r]=c;
 const int bits=5*k;const U64 mask=(U64(1)<<bits)-1;std::vector<U64> cur{(U64(c)<<bits)|goal_id},next;size_t filled=1;int depth=0;
 while(!cur.empty()&&(extra||filled<n)){if(depth>=253)throw std::runtime_error("PDB distance overflow");next.clear();size_t visited_layer=0;for(U64 state:cur){if(progress_enabled&&((visited_layer++&262143)==0))progress("preparing","bfs",{{"filled",static_cast<long long>(filled)},{"entries",static_cast<long long>(n)},{"depth",depth},{"frontier",static_cast<long long>(cur.size())},{"layer_done",static_cast<long long>(visited_layer-1)},{"layer_total",static_cast<long long>(cur.size())}});U64 id=state&mask;uint32_t blanks=state>>bits;unsigned p[6];uint32_t occupied=0;for(int i=0;i<k;i++){p[i]=(id>>(5*i))&31;occupied|=1u<<p[i];}for(int i=0;i<k;i++){unsigned from=p[i];uint32_t dst=adj[from]&blanks;while(dst){unsigned to=std::countr_zero(dst);dst&=dst-1;U64 moved=(id&~(U64(31)<<(5*i)))|(U64(to)<<(5*i));uint32_t index=rank(moved,k);if(seen[index]&(1u<<from))continue;uint32_t component=comp((full^occupied)^(1u<<from)^(1u<<to),1u<<from);seen[index]|=component;if(dist[index]==255){dist[index]=depth+1;filled++;}else if(extra&&depth+1>dist[index])extra->records.push_back(ZeroAware::record(index,component,depth+1));next.push_back((U64(component)<<bits)|moved);}}}depth++;cur.swap(next);}
 if(filled!=n)throw std::runtime_error("incomplete PDB");
 progress("preparing","bfs_done",{{"filled",static_cast<long long>(filled)},{"entries",static_cast<long long>(n)},{"depth",depth}});
 if(extra){progress("preparing","sort_overrides");std::sort(extra->records.begin(),extra->records.end());extra->index(n);}
 return dist;
}
inline void write_pdb(const fs::path& p,const std::vector<uint8_t>& d){fs::create_directories(p.parent_path());auto tmp=p.string()+".tmp";std::ofstream out(tmp,std::ios::binary);out.write(reinterpret_cast<const char*>(d.data()),d.size());out.close();if(!out)throw std::runtime_error("PDB write failed");fs::rename(tmp,p);}
}
