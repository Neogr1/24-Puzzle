#include "incremental.hpp"
#include "line_fusion.hpp"
#include <chrono>
#include <iostream>
#include <random>
#include <sstream>
#include <unordered_map>
using namespace p24;
using Clock=std::chrono::steady_clock;
using Cases=std::vector<std::pair<Board,int>>;
Cases read_cases(const char* path,size_t n){
    std::ifstream in(path);if(!in)throw std::runtime_error("missing corpus");std::string l;Cases a;
    while(std::getline(in,l)){if(l.empty()||l[0]=='#')continue;std::istringstream row(l);int id,d;Board b{};
        if(!(row>>id>>d))throw std::logic_error("bad corpus");
        for(auto& t:b){int x;if(!(row>>x)||x<0||x>=25)throw std::logic_error("bad tile");t=x;}
        if(!solvable(b))throw std::logic_error("bad parity");
        a.emplace_back(b,d);}
    if(a.size()!=n)throw std::logic_error("corpus coverage");
    return a;
}
int main(int argc,char**argv){try{
    if(argc!=4)throw std::invalid_argument("usage: line_fusion_pdb DB KORF UNIFORM");
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;h.line_fusion=true;h.configure_fusion();IncrementalHeuristic inc(h);h.fusion_winners=true;IncrementalHeuristic winners(h);
    Cases exact{{goal(),0}};std::unordered_map<Key,int,Hash> seen{{pack(goal()),0}};
    for(size_t i=0;i<exact.size();++i){auto [b,d]=exact[i];if(d==12)continue;int z=blank(b);for(int m=0;m<4;++m){int q=neighbor(z,m);if(q<0)continue;auto c=b;std::swap(c[z],c[q]);if(seen.emplace(pack(c),d+1).second)exact.emplace_back(c,d+1);}}
    if(exact.size()!=42272)throw std::logic_error("exact coverage");
    auto korf=read_cases(argv[2],50),uniform=read_cases(argv[3],100);
    Cases random;std::mt19937 rng(241208);for(int i=0;i<10000;++i){auto b=goal();std::shuffle(b.begin(),b.end(),rng);if(!solvable(b))std::swap(*std::find(b.begin(),b.end(),0),*std::find(b.begin(),b.end(),1));if(!solvable(b))throw std::logic_error("random parity");random.emplace_back(b,-1);}
    auto& p=h.pdbs.front();std::vector<uint32_t> masks;
    for(int s=0;s<2;++s)for(const auto& g:p.groups){uint32_t mask=0;for(int t:g)mask|=1u<<(s?transpose(t):t);masks.push_back(mask);}
    const auto covers=p24fusion::covers(masks);DynamicCover old;old.build(masks);
    std::cerr<<"covers="<<covers.size()<<" maximal="<<old.size()<<'\n';
    auto calc=[&](const Board& b){Board pos{},tr{};for(int i=0;i<25;++i){pos[b[i]]=i;tr[transpose(b[i])]=transpose(i);}
        std::vector<int> residual;DynamicCover::Values v{};int m=manhattan(b);
        for(int s=0;s<2;++s)for(size_t j=0;j<p.groups.size();++j){const auto& x=s?tr:pos;U64 id=0;int d=0;for(int t:p.groups[j]){id=(id<<5)|x[t];d+=md(t,x[t]);}int y=p.lookup(j,id,d,x[BLANK])-d;if(y<0||(y&1))throw std::logic_error("residual parity");v[residual.size()]=y;residual.push_back(y);}
        auto a=p24fusion::evaluate<5>(b,m,covers,residual);
        int base=m+std::max({a[0]-m,residual[0]+residual[1]+residual[2]+residual[3],residual[4]+residual[5]+residual[6]+residual[7]});
        if(a[0]!=line_conflict(b)||a[1]!=std::max(a[0],m+old.residual(v))||a[2]<a[1]||a[1]<base||(a[2]-m)&1)throw std::logic_error("fusion mismatch");
        if(h(b)!=a[2])throw std::logic_error("optimized full mismatch");
        return std::array<int,4>{a[0],base,a[1],a[2]};};
    std::cout<<"cohort,n,lc_mean,baseline_mean,dynamic_mean,fused_mean,gain_vs_base,gain_vs_dynamic,max_gain,baseline_seconds,fusion_seconds\n";
    for(auto [name,cases]:{std::pair{"exact12",&exact},std::pair{"korf50",&korf},std::pair{"own_uniform100",&uniform},std::pair{"uniform10000",&random}}){
        std::vector<int> base;auto t=Clock::now();for(auto& [b,d]:*cases){h.line_fusion=false;base.push_back(h(b));h.line_fusion=true;}double bs=std::chrono::duration<double>(Clock::now()-t).count();
        std::array<uint64_t,4> sums{};uint64_t gb=0,gd=0;int mx=0;size_t i=0;t=Clock::now();
        for(auto& [b,d]:*cases){auto a=calc(b);if(a[1]!=base[i++]||(d>=0&&a[3]>d))throw std::logic_error("reference bound");for(int j=0;j<4;++j)sums[j]+=a[j];gb+=a[3]>a[1];gd+=a[3]>a[2];mx=std::max(mx,a[3]-a[1]);}
        std::cout<<name<<','<<cases->size();for(auto n:sums)std::cout<<','<<double(n)/cases->size();std::cout<<','<<gb<<','<<gd<<','<<mx<<','<<bs<<','<<std::chrono::duration<double>(Clock::now()-t).count()<<'\n';
    }
    uint64_t edges=0;for(auto& [b,d]:exact){int a=calc(b)[3],z=blank(b);inc.reset(b);winners.reset(b);if(inc.value()!=a||winners.value()!=a)throw std::logic_error("reset mismatch");for(int k=0;k<4;++k){int q=neighbor(z,k);if(q<0)continue;auto c=b;int tile=c[q];std::swap(c[z],c[q]);int expected=calc(c)[3];if(std::abs(expected-a)>1||inc.after(c,tile,q,z)!=expected||winners.after(c,tile,q,z)!=expected)throw std::logic_error("edge/after mismatch");inc.move(c,tile,q,z);winners.move(c,tile,q,z);if(inc.value()!=expected||winners.value()!=expected)throw std::logic_error("move mismatch");inc.move(b,tile,z,q);winners.move(b,tile,z,q);if(inc.value()!=a||winners.value()!=a)throw std::logic_error("undo mismatch");++edges;}}
    if(edges!=141084)throw std::logic_error("edge coverage");std::cerr<<"PASS edges="<<edges<<'\n';
    uint64_t checksum=0,random_edges=0;auto t=Clock::now();
    for(auto [b,d]:random){inc.reset(b);winners.reset(b);int a=h(b);if(inc.value()!=a||winners.value()!=a)throw std::logic_error("random reset");int z=blank(b);for(int k=0;k<4;++k){int q=neighbor(z,k);if(q<0)continue;auto c=b;int tile=c[q];std::swap(c[z],c[q]);int v=inc.after(c,tile,q,z);if(v!=h(c)||v!=winners.after(c,tile,q,z)||std::abs(v-a)>1)throw std::logic_error("random child");checksum+=v;++random_edges;}}
    std::cerr<<"PASS random_edges="<<random_edges<<" checksum="<<checksum<<" seconds="<<std::chrono::duration<double>(Clock::now()-t).count()<<'\n';
    // Separately time reset plus all nonreverse-agnostic sibling evaluations
    // using a frozen uniform corpus. Same checksum, no search ordering effects.
    std::cout.flush();std::cerr<<"mode,parents,edges,seconds,checksum\n";
    for(bool win:{false,true}){
        auto& e=win?winners:inc;uint64_t sum=0,n=0;auto begin=Clock::now();
        for(int rep=0;rep<20;++rep)for(auto [b,d]:random){
            e.reset(b);int z=blank(b);for(int k=0;k<4;++k){int q=neighbor(z,k);if(q<0)continue;auto c=b;int tile=c[q];std::swap(c[z],c[q]);sum+=e.after(c,tile,q,z);++n;}}
        if(sum!=checksum*20||n!=random_edges*20)throw std::logic_error("timed sibling checksum");
        std::cerr<<(win?"winners":"fusion")<<','<<random.size()*20<<','<<n<<','<<std::chrono::duration<double>(Clock::now()-begin).count()<<','<<sum<<'\n';
    }
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
