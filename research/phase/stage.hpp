#pragma once
#include <random>
#include <unordered_set>
#define RELATIVE_BEAM_LIBRARY
#define RELATIVE_SHARED
namespace moving {
#include "../relative_beam.cpp"
}
#undef RELATIVE_SHARED
#undef RELATIVE_BEAM_LIBRARY
static std::unique_ptr<moving::Atlas> atlas;
void prepare(const Heuristic& h){
    atlas=std::make_unique<moving::Atlas>(h.pdbs.at(0));
    moving::audit(*atlas);
}
namespace moving {
// Rooted at the solved position, heading towards the complete input.
// No corner constraint. Each record carries 8 group distances, so a
// child needs 2 random PDB lookups even for noncanonical target blanks.
struct Entry {
    Key key;
    uint32_t parent;
    uint8_t g,z,move,h;
    std::array<uint8_t,8> costs;
};
static_assert(sizeof(Entry)==32);
struct ReverseTask {
    const Atlas& a;
    const Layout* l;
    int hole;
    ReverseTask(const Atlas& data,const Board& start):a(data),l(data.layouts[blank(start)]),hole(blank(start)){}
    Entry root(const Board& start)const{
        auto b=inverse(start);
        Eval e(a,b,BLANK);
        Entry r{pack(b),UINT32_MAX,0,BLANK,255,uint8_t(e.bound()),{}};
        for(int i=0;i<8;i++)r.costs[i]=e.v[i/4][i%4];
        return r;
    }
    struct Local {
        int sum[2]{};
        uint32_t ids[2][4]{};
    };
    Local expand(const Entry& n,const Board& b)const{
        Local x;
        for(int i=0;i<8;i++)x.sum[i/4]+=n.costs[i];
        for(int p=0;p<N;p++)if(p!=n.z){
            int t=b[p];
            for(int j=0;j<2;j++){
                int g=l[j].group[t];
                x.ids[j][g]|=uint32_t(l[j].map[g][p])<<l[j].shift[t];
            }
        }
        return x;
    }
    int update(const Local& x,Entry& r,int tile,int from,int to)const{
        int h=0;
        for(int j=0;j<2;j++){
            int g=l[j].group[tile];
            const auto& map=l[j].map[g];
            auto k=x.ids[j][g]+(uint32_t(map[to]-map[from])<<l[j].shift[tile]);
            int d=l[j].table[g]->value(k,map[from]);
            h=std::max(h,x.sum[j]+d-r.costs[j*4+g]);
            r.costs[j*4+g]=d;
        }
        return h;
    }
    // The relative permutation stores a hole label equal to the original
    // blank position. moved_key uses 24 XOR tile as its field difference.
    Key child_key(const Entry& n,int q,int tile)const{
        return moved_key(n.key,n.z,q,BLANK^hole^tile);
    }
};
void check_reverse(const Atlas& a){
    std::mt19937 rng(92177);uint64_t edges=0;
    Board origin=goal();
    for(int i=0;i<1000;i++){
        std::shuffle(origin.begin(),origin.end(),rng);
        ReverseTask task(a,origin);
        auto parent=task.root(origin);
        for(int d=0;d<24;d++){
            auto b=unpack(parent.key);
            auto x=task.expand(parent,b);
            std::array<Entry,4> next;
            int count=0;
            for(int m=0;m<4;m++){
                int z=parent.z,q=neighbor(z,m);if(q<0)continue;
                auto n=parent;
                n.key=task.child_key(parent,q,b[q]);n.z=q;
                n.h=task.update(x,n,b[q],q,z);
                auto child=b;std::swap(child[q],child[z]);
                Eval oracle(a,child,q);
                if(pack(child)!=n.key||n.h!=oracle.bound())throw std::logic_error("reverse child");
                for(int k=0;k<8;k++)if(n.costs[k]!=oracle.v[k/4][k%4])throw std::logic_error("reverse group");
                ++edges;next[count++]=n;
            }
            parent=next[rng()%count];
        }
    }
    std::cerr<<"cached reverse edges "<<edges<<" OK\n";
}
// Weighted best-first across depths. Each improved arrival has an immutable
// parent link. An older, higher-g entry can remain in OPEN but never expands.
void reverse_best(const Board& start,Result& r,Trace& t,Time end,size_t cap=12500000){
    ReverseTask task(*atlas,start);
    const uint32_t none=UINT32_MAX;
    const Key solved=pack(goal());
    const int mask=(1<<24)-1;
    std::vector<uint32_t> slots(mask+1,none);
    std::vector<Entry> v;v.reserve(cap);
    GroupedOpen open;
    auto stamp=Clock::now();
    double budget=seconds_left(end);
    auto first=task.root(start);
    v.push_back(first);slots[Hash{}(first.key)&mask]=0;
    open.reweight(1.43);open.push(0,0,first.h);
    bool cooled=false;unsigned iterations=0;
    while(!open.empty()&&v.size()+4<=cap){
        if((iterations++&255)==0){
            auto left=seconds_left(end);
            if(left<.025)break;
            if(!cooled&&left<.55*budget){open.reweight(1.27);cooled=true;}
        }
        auto i=open.top();open.pop();
        auto cur=v[i];
        if(cur.g+cur.h>=int(r.path.size()))continue;
        auto at=Hash{}(cur.key)&mask;
        while(v[slots[at]].key!=cur.key)at=(at+1)&mask;
        if(slots[at]!=i)continue;
        auto b=unpack(cur.key);
        auto x=task.expand(cur,b);
        t.rev_e++;
        for(int m=0;m<4;m++){
            int q=neighbor(cur.z,m);
            if(q<0||m==(cur.move^1))continue;
            auto key=task.child_key(cur,q,b[q]);
            int g=cur.g+1;
            auto s=Hash{}(key)&mask;
            while(slots[s]!=none&&v[slots[s]].key!=key)s=(s+1)&mask;
            if(slots[s]!=none&&v[slots[s]].g<=g)continue;
            Entry n{key,i,uint8_t(g),uint8_t(q),uint8_t(m),0,cur.costs};
            n.h=task.update(x,n,b[q],q,cur.z);
            if(g+n.h>=int(r.path.size()))continue;
            if(key==solved){
                std::string p(1,LABEL[m^1]);
                for(auto j=i;j!=0;j=v[j].parent)p+=LABEL[v[j].move^1];
                if(int(p.size())!=g||!replay(start,p)||g<r.lower)throw std::logic_error("root reverse path");
                r.path=std::move(p);
                if(g==r.lower)return;
                continue;
            }
            slots[s]=v.size();open.push(v.size(),g,n.h);v.push_back(n);
        }
    }
    (void)stamp;
}
}
void stage(const Board& b,const Heuristic&,int mode,Time end,Result& r,Trace& t){
    if(mode<1||mode>3)throw std::invalid_argument("mode 1 mix, 2 reverse-only, 3 beam-only");
    if(mode!=2){
        for(int first:{0,8}){
            if(int(r.path.size())<=r.lower||seconds_left(end)<.15)break;
            int width=32768;
            auto ans=moving::run(*atlas,b,width,first,0,int(r.path.size()),end);
            t.rev_e+=ans.expanded;t.passes++;
            if(!ans.moves.empty()){
                if(ans.moves.size()>=r.path.size()||int(ans.moves.size())<r.lower||!replay(b,ans.moves))
                    throw std::logic_error("relative path");
                r.path=std::move(ans.moves);
            }
        }
    }
    t.relative=r.path.size();
    if(mode!=3&&seconds_left(end)>.15&&int(r.path.size())>r.lower)
        moving::reverse_best(b,r,t,end);
}
