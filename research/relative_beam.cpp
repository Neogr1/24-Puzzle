// A beam over the relative permutation of two moving endpoints.
// Build with g++ -O3 -march=native -std=c++20 -Isrc research/relative_beam.cpp -lz
#include "pdb.hpp"
#include <chrono>
#include <numeric>
#include <sstream>
#include <unordered_set>
#include <random>
using namespace p24;
using Clock=std::chrono::steady_clock;
using Perm=Board;
Perm inverse(const Perm& a){
    Perm r;
    for(int i=0;i<N;i++)r[a[i]]=i;
    return r;
}
int sym(int s,int x){
    if(s&4)x=transpose(x);
    if(s&1)x=(x/5)*5+4-x%5;
    if(s&2)x=20-5*(x/5)+x%5;
    return x;
}
#ifdef RELATIVE_SHARED
// Reuse the canonical 6666 tables, and give only the six new blank
// placements their own compact supplements. Child lookups include
// target cell 24 as an ordinary tile when the target hole is elsewhere.
inline std::string patch_root="db";
struct Table {
    const Pdb* shared=nullptr;
    size_t index=0;
    std::unique_ptr<ComponentSupplement> supplement;
    std::vector<uint8_t> values;
    unsigned width=0;
    int distance[6][N]{};
    void setup(const Pdb& p,int z,const std::vector<int>& group){
        for(int j=0;j<6;j++)for(int x=0;x<N;x++)distance[j][x]=md(group[5-j],x);
        if(z==-1||z==24){shared=&p;index=z==-1?0:3;return;}
        auto file=patch_root+"/patch"+std::to_string(z)+".bin";
        progress_group="patch "+std::to_string(z);
        auto raw=read_pdb(file,entries(6),group);
        auto zero=ZeroAware::read(file+".zero.gz",raw.size(),group);
        supplement=std::make_unique<ComponentSupplement>(
            ComponentSupplement::build(std::move(zero),raw,6,p.component_index));
        width=3;values=pack_residual(raw,group,width);
        if(values.empty()){width=4;values=pack_residual(raw,group,width);}
        if(values.empty())throw std::runtime_error("patch residual overflow");
        progress("loading","group_done");
        std::cerr<<"patch "<<z<<" bytes "<<values.size()+supplement->bytes()<<'\n';
    }
    bool ready()const{return shared||bool(supplement);}
    int value(uint32_t id,int z)const{
        int m=0;
        for(int j=0;j<6;j++)m+=distance[j][(id>>(5*j))&31];
        if(shared)return shared->lookup(index,id,m,z);
        size_t rank=rank6_fixed(id),bit=rank*width,off=bit/8;
        unsigned word=unsigned(values[off])|(unsigned(values[off+1])<<8);
        int base=m+2*int((word>>(bit%8))&((1u<<width)-1));
        return supplement->lookup(rank,id,z,base);
    }
};
#else
struct Table {
    std::vector<uint8_t> base;
    ZeroAware zero;
#ifdef COMPACT_ATLAS
    int distance[6][N]{};
#endif
    void load(std::string file,const std::vector<int>& group){
        base=read_pdb(file,entries(6),group);
        zero=ZeroAware::read(file+".zero.gz",base.size(),group);
#ifdef COMPACT_ATLAS
        zero.enable_direct(base);
        auto small=pack_residual(base,group,4);
        if(small.empty())throw std::logic_error("4-bit residual overflow");
        base.swap(small);
        for(int j=0;j<6;j++)for(int p=0;p<N;p++)distance[j][p]=md(group[5-j],p);
#endif
    }
    int value(uint32_t id,int z)const{
        auto i=rank6_fixed(id);
#ifdef COMPACT_ATLAS
        int value=2*((base[i>>1]>>((i&1)*4))&15);
        for(int j=0;j<6;j++)value+=distance[j][(id>>(j*5))&31];
        return zero.lookup(i,z,value);
#else
        return zero.lookup(i,z,base[i]);
#endif
    }
};
#endif
struct Layout {
    int map[4][N]{},group[N]{},shift[N]{};
    const Table* table[4]{};
    // Three rectangles are D4 images of the same 2x3 table.
    // Their target free space is connected, so the goal component is identical.
    void setup(int s,int hole,const Table& rectangle,const Table& patch){
        int assigned[N]{};
        auto rect=partition("6666")[0];
        for(int g=0;g<4;g++){
            auto cells=rect;
            if(g==3){cells={12,17,18,19,22,23,24};std::erase(cells,hole);}
            table[g]=g==3?&patch:&rectangle;
            for(int i=0;i<N;i++){
                int t=sym(s,i);
                // upper right -> upper left via CCW, lower left via CW
                int u=map[g][i]=sym(g==1?6:g==2?5:0,t);
                auto it=std::find(cells.begin(),cells.end(),u);
                if(it==cells.end())continue;
                assigned[i]++;group[i]=g;shift[i]=5*(5-int(it-cells.begin()));
            }
        }
        for(int i=0;i<N;i++)if(assigned[i]!=int(sym(s,i)!=hole))throw std::logic_error("partition");
    }
};
struct Atlas {
    Table rect,patch[N];
    Layout layouts[N][2];
#ifdef RELATIVE_SHARED
    explicit Atlas(const Pdb& p){
        if(!p.component_mode||p.groups!=partition("6666"))throw std::invalid_argument("shared 6666 required");
        rect.setup(p,-1,p.groups[0]);
        for(int z:{12,17,18,19,22,23,24}){
            std::vector<int> g{12,17,18,19,22,23,24};
            std::erase(g,z);patch[z].setup(p,z,g);
        }
#else
    Atlas(){
        auto groups=partition("6666");
        rect.load("db/6666/"+group_name(groups[0])+".bin",groups[0]);
        for(int z:{12,17,18,19,22,23,24}){
            std::vector<int> g{12,17,18,19,22,23,24};
            std::erase(g,z);
            patch[z].load(z==24?"db/6666/"+group_name(g)+".bin":"db/patch"+std::to_string(z)+".bin",g);
        }
#endif
        for(int z=0;z<N;z++){
            int count=0;
            for(int s=0;s<8&&count<2;s++){
                int t=sym(s,z);
#ifdef RELATIVE_SHARED
                if(!patch[t].ready())continue;
#else
                if(patch[t].base.empty())continue;
#endif
                layouts[z][count++].setup(s,t,rect,patch[t]);
            }
            if(count!=2)throw std::logic_error("missing frame");
        }
    }
};
// Group ids fit in 30 bits. Only the two groups containing the moved tile
// need a lookup. Discard the cache on an orientation change.
struct CachedGroups {
    uint32_t id[2][4];
    uint8_t v[2][4],m;
};
struct EmptyGroups {};
struct Eval {
    const Layout* l;
    uint32_t id[2][4]{};
    int v[2][4],sum[2]{},m=0;
    Eval(const Atlas& atlas,const Perm& b,int z):l(atlas.layouts[b[z]]){
        for(int p=0;p<N;p++)if(p!=z){
            int t=b[p];m+=md(p,t);
            for(int j=0;j<2;j++){
                int g=l[j].group[t];
                id[j][g]|=uint32_t(l[j].map[g][p])<<l[j].shift[t];
            }
        }
        for(int j=0;j<2;j++)for(int g=0;g<4;g++){
            sum[j]+=v[j][g]=l[j].table[g]->value(id[j][g],l[j].map[g][z]);
        }
    }
    Eval(const Atlas& atlas,const Perm& b,int z,const CachedGroups& c):l(atlas.layouts[b[z]]),m(c.m){
        for(int j=0;j<2;j++)for(int g=0;g<4;g++){
            id[j][g]=c.id[j][g];sum[j]+=v[j][g]=c.v[j][g];
        }
    }
    void save(CachedGroups& c)const{
        c.m=m;
        for(int j=0;j<2;j++)for(int g=0;g<4;g++){c.id[j][g]=id[j][g];c.v[j][g]=v[j][g];}
    }
    void advance(CachedGroups& c,int t,int from,int to,int a,int b,int man)const{
        c.m=man;
        for(int j=0;j<2;j++){
            int g=l[j].group[t];const auto& map=l[j].map[g];
            c.id[j][g]+=uint32_t(map[to]-map[from])<<l[j].shift[t];
            c.v[j][g]=v[j][g]+(j?b:a)-sum[j];
        }
    }
    int bound()const{return std::max(sum[0],sum[1]);}
    int child(int j,int t,int from,int to)const{
        int g=l[j].group[t];
        auto& map=l[j].map[g];
        auto k=id[j][g]+(uint32_t(map[to]-map[from])<<l[j].shift[t]);
        return sum[j]-v[j][g]+l[j].table[g]->value(k,map[from]);
    }
};
struct State {
    Perm b;
    uint8_t z;
    void flip(){int t=b[z];b=inverse(b);z=t;}
};
template<bool Cache> struct WorkNode:State {
    uint8_t prev[2];
    int score;
    uint32_t trace;
    uint64_t hash;
    [[no_unique_address]] std::conditional_t<Cache,CachedGroups,EmptyGroups> groups;
};
struct Link {uint32_t parent;uint8_t side,move;};
std::string path(const std::vector<Link>& history,Link link){
    std::string front,back;
    for(;;){
        if(link.side)back+=LABEL[link.move^1];else front+=LABEL[link.move];
        if(link.parent==UINT32_MAX)break;
        link=history[link.parent];
    }
    std::reverse(front.begin(),front.end());
    return front+back;
}
struct Answer {std::string moves;long long expanded=0;};
template<bool Cache=false,typename Ranking=std::nullptr_t> Answer run(const Atlas& atlas,Board start,int width,int first,int period,int upper,Clock::time_point deadline=Clock::time_point::max(),Ranking ranker=nullptr){
    // first=0 starts at the other end, first>=upper never flips.
    // A negative first starts in reverse and returns to forward at -first.
    // A discarded state is not a proof. An empty result means no improvement found.
    Answer ans;
    const auto target=goal();
    if(start==target)return ans;
    using Node=WorkNode<Cache>;
    Node root{};
    root.b=start;root.z=blank(start);root.prev[0]=root.prev[1]=255;root.trace=UINT32_MAX;
    std::vector<Node> layer{root},next;
    std::vector<Link> history;
    next.reserve(width*4);layer.reserve(width*4);history.reserve(width*110);
    int size=1;while(size<8*width)size*=2;
    std::vector<int> slot(size);
    int side=0,start_depth=0;
    // A paired search can resume at the boundary just before a reversal.
    // The saved layer must carry its parent links and the orientation in
    // which its cached groups were computed.
    if constexpr(requires{ranker->resume(layer,history,side);})
        start_depth=ranker->resume(layer,history,side);
    for(int depth=start_depth;depth<upper-1&&!layer.empty();depth++){
        if constexpr(requires{ranker->save(layer,history,side,depth);})
            ranker->save(layer,history,side,depth);
        bool flip=first<0 ? (depth==0||depth==-first) :
            (depth==first||(period>0&&depth>first&&(depth-first)%period==0));
        if(flip)side^=1;
        next.clear();std::fill(slot.begin(),slot.end(),-1);
        for(auto& n:layer){
            if((ans.expanded&255)==0&&Clock::now()>=deadline)return ans;
            if(flip)n.flip();
            int z=n.z;
            Eval e=[&](){
                if constexpr(Cache){
                    if(depth&&!flip)return Eval(atlas,n.b,z,n.groups);
                }
                return Eval(atlas,n.b,z);
            }();
            if constexpr(Cache)if(!depth||flip)e.save(n.groups);
            if(depth+e.bound()>=upper)continue;
            ans.expanded++;
            for(int m=0;m<4;m++){
                int q=neighbor(z,m);
                if(q<0||m==(n.prev[side]^1))continue;
                int t=n.b[q];
                Node r=n;
                std::swap(r.b[z],r.b[q]);r.z=q;r.prev[side]=m;
                if(r.b==target){
                    ans.moves=path(history,{n.trace,uint8_t(side),uint8_t(m)});
                    if(!replay(start,ans.moves)||int(ans.moves.size())!=depth+1)throw std::logic_error("replay");
                    return ans;
                }
                r.hash=Hash{}(pack(r.b))^(q*0x9e3779b97f4a7c15ULL);
                int i=r.hash&(size-1);
                while(slot[i]!=-1&&(r.z!=next[slot[i]].z||r.b!=next[slot[i]].b))i=(i+1)&(size-1);
                if(slot[i]!=-1)continue;
                int a=e.child(0,t,q,z),b=e.child(1,t,q,z),h=std::max(a,b);
                if(depth+1+h>=upper)continue;
                int man=e.m+md(t,z)-md(t,q);
                if constexpr(Cache)e.advance(r.groups,t,q,z,a,b,man);
                if constexpr(std::is_same_v<Ranking,std::nullptr_t>){
                    int down=0;
                    for(int k=0;k<4;k++){
                        int p=neighbor(q,k);
                        if(p>=0&&md(p,r.b[p])>md(q,r.b[p]))down++;
                    }
                    r.score=h*1024+4*std::min(a,b)+2*man-3*down;
                }else r.score=(*ranker)(r.b,q,a,b);
                slot[i]=next.size();next.push_back(r);
            }
        }
        int keep=width;
        if constexpr(requires{ranker->limit(depth,width);})keep=ranker->limit(depth,width);
        if(int(next.size())>keep){
            if constexpr(requires{ranker->diversify(next,history,depth,width);})
                ranker->diversify(next,history,depth,width);
            std::nth_element(next.begin(),next.begin()+keep,next.end(),[](const Node& a,const Node& b){
                return a.score!=b.score?a.score<b.score:a.hash<b.hash;
            });
            next.resize(keep);
        }
        for(auto& n:next){
            history.push_back({n.trace,uint8_t(side),n.prev[side]});
            n.trace=history.size()-1;
        }
        layer.swap(next);
        if constexpr(requires{ranker->observe(layer,depth,flip,side);})
            ranker->observe(layer,depth,flip,side);
    }
    return ans;
}
void audit(const Atlas& atlas){
    long long seen=0,edges=0;
    std::mt19937 rng(112358);
    for(int z=0;z<N;z++)for(int trial=0;trial<100;trial++){
        State n{goal(),uint8_t(z)};
        for(int depth=0;depth<=60;depth++){
            Eval e(atlas,n.b,n.z);
            if(e.bound()>depth||e.bound()<e.m||(depth-e.bound())%2)throw std::logic_error("bound");
            seen++;
            for(int m=0;m<4;m++){
                int q=neighbor(n.z,m);if(q<0)continue;
                State r=n;std::swap(r.b[q],r.b[n.z]);r.z=q;
                Eval f(atlas,r.b,q);
                for(int j=0;j<2;j++)if(f.sum[j]!=e.child(j,n.b[q],q,n.z)||std::abs(f.sum[j]-e.sum[j])!=1)
                    throw std::logic_error("delta");
                edges++;
            }
            if(rng()&1)n.flip();
            int q=-1;while(q<0)q=neighbor(n.z,rng()%4);
            std::swap(n.b[q],n.b[n.z]);n.z=q;
        }
    }
    std::cerr<<"walk states "<<seen<<" edges "<<edges<<" OK\n";
}
#ifndef RELATIVE_BEAM_LIBRARY
int main(int argc,char** argv){
    Atlas atlas;
    if(argc==1){audit(atlas);return 0;}
    if(argc!=4)return 2;
    int width=std::stoi(argv[1]),first=std::stoi(argv[2]),period=std::stoi(argv[3]);
    if(width<1||width>65536||first < -180||period<0||(first<0&&period!=0))return 2;
    std::string name;int upper;
    while(std::cin>>name>>upper){
        Board b;
        for(auto& t:b){int x;if(!(std::cin>>x)||x<0||x>=N)return 2;t=x;}
        if(!solvable(b)||upper<1||upper>181)return 2;
        auto t=Clock::now();
        auto a=run(atlas,b,width,first,period,upper);
        double sec=std::chrono::duration<double>(Clock::now()-t).count();
        std::cout<<name<<','<<width<<','<<first<<','<<period<<','<<upper<<','<<a.expanded<<','<<sec<<','<<a.moves<<std::endl;
    }
}
#endif
