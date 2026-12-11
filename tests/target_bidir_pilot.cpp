// Research-only simultaneous bidirectional weighted search, single CPU.
#include "target_landmark_pdb.hpp"
#include "incremental.hpp"
#include "grouped_open.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <unordered_map>
using namespace p24;
using Clock=std::chrono::steady_clock;
struct Case {int id,known;Board b;};
std::vector<Case> read_cases(const char* path){
    std::ifstream f(path);if(!f)throw std::runtime_error("missing corpus");
    std::vector<Case> v;std::string l;
    while(std::getline(f,l)){if(l.empty()||l[0]=='#')continue;std::istringstream s(l);Case c{};
        if(!(s>>c.id>>c.known))throw std::logic_error("bad case");
        for(auto& t:c.b){int x;if(!(s>>x)||x<0||x>=N)throw std::logic_error("bad tile");t=uint8_t(x);}
        if(!solvable(c.b))throw std::logic_error("bad board");
        v.push_back(c);}
    return v;
}
struct Record{Key key;uint32_t parent,g;uint16_t h;uint8_t z,move;};
constexpr uint32_t NONE=UINT32_MAX;
struct Side{
    std::vector<Record> nodes;std::unordered_map<Key,uint32_t,Hash> index;GroupedOpen open;
    uint64_t expanded=0,legal=0,inverse=0,duplicate=0,bound=0,enqueued=0;
    bool capped=false;
    void add(Key k,uint32_t parent,uint32_t g,int h,int z,int m){
        if(h<0||h>UINT16_MAX)throw std::logic_error("bad heuristic");
        auto id=uint32_t(nodes.size());nodes.push_back({k,parent,g,uint16_t(h),uint8_t(z),uint8_t(m)});index[k]=id;open.push(id,g,uint16_t(h));
    }
    std::string prefix(uint32_t id)const{
        std::string s;for(;nodes[id].parent!=NONE;id=nodes[id].parent)s+=LABEL[nodes[id].move];
        std::reverse(s.begin(),s.end());return s;
    }
    std::string suffix(uint32_t id)const{
        std::string s;for(;nodes[id].parent!=NONE;id=nodes[id].parent)s+=LABEL[nodes[id].move^1];return s;
    }
    void clean(int upper){
        while(!open.empty()){auto id=open.top();auto& r=nodes[id];if(index.at(r.key)==id&&int(r.g)+r.h<upper)break;open.pop();}
    }
};
struct Result{std::string path;bool found=false;double seconds=0;uint64_t meetings=0;int lower=0;};
void run_case(const Case& c,const Heuristic& h,bool landmark){
    auto begin=Clock::now();auto end=begin+std::chrono::seconds(5);
    TargetLandmarkPdb target(h.pdbs.at(0),c.b);IncrementalHeuristic evaluator(h);
    constexpr size_t cap=2000000; // per direction, immutable records
    Side f,b;
    for(auto* s:{&f,&b}){s->nodes.reserve(100000);s->index.reserve(100000);s->open.reweight(2.2);}
    auto reverse_h=[&](const Board& x){return landmark?target(x):target.lc(x);};
    int hf=h(c.b),hb=reverse_h(goal());f.add(pack(c.b),NONE,0,hf,blank(c.b),255);b.add(pack(goal()),NONE,0,hb,BLANK,255);
    Result res;res.lower=std::max(hf,hb);int upper=INT32_MAX;double weight=2.2;
    auto meet=[&](Key k){
        auto i=f.index.find(k),j=b.index.find(k);if(i==f.index.end()||j==b.index.end())return;
        ++res.meetings;auto len=f.nodes[i->second].g+b.nodes[j->second].g;
        if(len>=uint32_t(upper))return;
        auto p=f.prefix(i->second)+b.suffix(j->second);
        if(p.size()!=len||!replay(c.b,p))throw std::logic_error("bad meeting");
        upper=int(len);res.path=std::move(p);res.found=true;
    };
    meet(pack(c.b));
    uint64_t ticks=0;
    while(Clock::now()<end){
        if(res.found&&upper==res.lower)break;
        if((ticks&255)==0){
            double t=std::chrono::duration<double>(Clock::now()-begin).count();
            double w=res.found?(t<2?1.4:1.1):2.2;
            if(w!=weight){weight=w;f.open.reweight(w);b.open.reweight(w);}
        }
        f.clean(upper);b.clean(upper);
        bool fa=!f.capped&&!f.open.empty(),ba=!b.capped&&!b.open.empty();if(!fa&&!ba)break;
        // Alternate in a 3:1 ratio: exploit the faster canonical incremental PDB.
        bool backward=ba&&(!fa||(ticks%4==3));++ticks;
        Side& s=backward?b:f;
        if(s.nodes.size()+4>cap){s.capped=true;continue;}
        auto id=s.open.top();s.open.pop();auto r=s.nodes[id];
        Board x=unpack(r.key);++s.expanded;
        if(!backward)evaluator.reset(x);
        for(int m=0;m<4;++m){
            int q=neighbor(r.z,m);if(q<0)continue;++s.legal;
            if(r.move!=255&&m==(r.move^1)){++s.inverse;continue;}
            int tile=x[q];Key k=moved_key(r.key,r.z,q,tile);uint32_t g=r.g+1;
            auto it=s.index.find(k);if(it!=s.index.end()&&s.nodes[it->second].g<=g){++s.duplicate;continue;}
            std::swap(x[r.z],x[q]);int v=backward?reverse_h(x):evaluator.after(x,tile,q,r.z);std::swap(x[r.z],x[q]);
            if(int(g)+v>=upper){++s.bound;continue;}
            s.add(k,id,g,v,q,m);++s.enqueued;meet(k);
        }
    }
    res.seconds=std::chrono::duration<double>(Clock::now()-begin).count();
    if(res.found&&(int(res.path.size())<res.lower||!replay(c.b,res.path)||(c.known>=0&&int(res.path.size())<c.known)))throw std::logic_error("invalid result");
    for(auto* s:{&f,&b})if(s->legal!=s->inverse+s->duplicate+s->bound+s->enqueued)throw std::logic_error("bad accounting");
    std::cout<<c.id<<','<<res.found<<','<<(res.found&&int(res.path.size())==res.lower)<<','<<res.lower<<','<<(res.found?int(res.path.size()):-1)<<','<<f.expanded+b.expanded<<','<<std::fixed<<std::setprecision(6)<<res.seconds<<','<<f.nodes.size()+b.nodes.size()<<','<<res.path<<',';
    for(int i=0;i<N;++i)std::cout<<(i?" ":"")<<int(c.b[i]);
    std::cout<<','<<c.known<<','<<hf<<','<<hb<<','<<f.expanded<<','<<b.expanded<<','<<res.meetings<<','<<f.capped<<','<<b.capped<<','<<f.legal+b.legal<<','<<f.inverse+b.inverse<<','<<f.duplicate+b.duplicate<<','<<f.bound+b.bound<<','<<f.enqueued+b.enqueued<<'\n';
}
void audit(const std::vector<Case>& cases,const Heuristic& h){
    uint64_t count=0,edges=0,gains=0;int maxgain=0;long long lc=0,pdb=0;
    for(size_t i=0;i<cases.size();++i){
        const auto& c=cases[i];TargetLandmarkPdb a(h.pdbs.at(0),c.b),v(h.pdbs.at(0),c.b,true);
        int base=a.lc(goal()),bound=a(goal()),other=v(goal());
        if(bound<base||other<base||(c.known>=0&&(bound>c.known||other>c.known))||((bound-base)&1)||((other-base)&1))throw std::logic_error("root bound invalid");
        lc+=base;pdb+=bound;gains+=bound>base;maxgain=std::max(maxgain,bound-base);
        // Exact BFS around arbitrary targets, including interior blanks.
        if(i>=16)continue;
        std::vector<std::pair<Board,int>> q{{c.b,0}};std::unordered_map<Key,int,Hash> seen{{pack(c.b),0}};
        for(size_t j=0;j<q.size();++j){
            auto [x,d]=q[j];int hv=a(x),vv=v(x);
            if(hv<a.lc(x)||vv<v.lc(x)||hv>d||vv>d||((d-hv)&1)||((d-vv)&1))throw std::logic_error("admissibility or parity");
            ++count;
            if(d==7)continue;
            int z=blank(x);
            for(int m=0;m<4;++m){int p=neighbor(z,m);if(p<0)continue;auto y=x;std::swap(y[z],y[p]);++edges;
                if(std::abs(a(y)-hv)>1||std::abs(v(y)-vv)>1)throw std::logic_error("consistency");
                if(seen.emplace(pack(y),d+1).second)q.emplace_back(y,d+1);
            }
        }
    }
    std::cout<<"targets="<<cases.size()<<" exact_states="<<count<<" edges="<<edges<<" lc_mean="<<double(lc)/cases.size()<<" landmark_mean="<<double(pdb)/cases.size()<<" improved="<<gains<<" max_gain="<<maxgain<<'\n';
}
int main(int argc,char**argv){try{
    if(argc!=4&&argc!=6)throw std::invalid_argument("usage: target_bidir DB CORPUS audit|lc|landmark [offset count]");
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    auto cases=read_cases(argv[2]);std::string mode=argv[3];
    if(mode=="audit"){audit(cases,h);return 0;}
    if(argc!=6||(mode!="lc"&&mode!="landmark"))throw std::invalid_argument("bad mode");
    size_t start=std::stoul(argv[4]),n=std::stoul(argv[5]);if(start>cases.size()||n>cases.size()-start)throw std::invalid_argument("range");
    std::cout<<"case,found,optimal,lower,length,expanded,seconds,peak_nodes,path,board,known_optimal,forward_root_h,reverse_root_h,forward_expanded,reverse_expanded,meetings,forward_cap,reverse_cap,legal,inverse,duplicate,bound,enqueued\n";
    for(size_t i=start;i<start+n;++i)run_case(cases[i],h,mode=="landmark");
    return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
