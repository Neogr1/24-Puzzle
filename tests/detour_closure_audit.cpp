#include "pdb.hpp"
#include "line_fusion.hpp"
#include "detour_closure.hpp"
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
    if(argc!=4)throw std::invalid_argument("usage: detour_closure_audit DB KORF UNIFORM");
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;
    Cases exact{{goal(),0}};std::unordered_map<Key,int,Hash> seen{{pack(goal()),0}};
    for(size_t i=0;i<exact.size();++i){auto [b,d]=exact[i];if(d==12)continue;int z=blank(b);for(int m=0;m<4;++m){int q=neighbor(z,m);if(q<0)continue;auto c=b;std::swap(c[z],c[q]);if(seen.emplace(pack(c),d+1).second)exact.emplace_back(c,d+1);}}
    if(exact.size()!=42272)throw std::logic_error("exact coverage");
    auto korf=read_cases(argv[2],50),uniform=read_cases(argv[3],100);
    Cases random;std::mt19937 rng(241208);for(int i=0;i<10000;++i){auto b=goal();std::shuffle(b.begin(),b.end(),rng);if(!solvable(b))std::swap(*std::find(b.begin(),b.end(),0),*std::find(b.begin(),b.end(),1));if(!solvable(b))throw std::logic_error("random parity");random.emplace_back(b,-1);}
    auto& p=h.pdbs.front();std::vector<uint32_t> masks;
    for(int s=0;s<2;++s)for(const auto& g:p.groups){uint32_t mask=0;for(int t:g)mask|=1u<<(s?transpose(t):t);masks.push_back(mask);}
    const auto covers=p24fusion::covers(masks);DynamicCover old;old.build(masks);
    std::array<uint32_t,8> m{};std::copy(masks.begin(),masks.end(),m.begin());p24detour::Closure<5,4> closure(m);
    struct Eval{int base,fused,closed;uint64_t choices;};
    std::cerr<<"covers="<<covers.size()<<" maximal="<<old.size()<<'\n';
    auto calc=[&](const Board& b){Board pos{},tr{};for(int i=0;i<25;++i){pos[b[i]]=i;tr[transpose(b[i])]=transpose(i);}
        std::vector<int> residual;DynamicCover::Values v{};int m=manhattan(b);
        for(int s=0;s<2;++s)for(size_t j=0;j<p.groups.size();++j){const auto& x=s?tr:pos;U64 id=0;int d=0;for(int t:p.groups[j]){id=(id<<5)|x[t];d+=md(t,x[t]);}int y=p.lookup(j,id,d,x[BLANK])-d;if(y<0||(y&1))throw std::logic_error("residual parity");v[residual.size()]=y;residual.push_back(y);}
        auto a=p24fusion::evaluate<5>(b,m,covers,residual);
        int base=m+std::max({a[0]-m,residual[0]+residual[1]+residual[2]+residual[3],residual[4]+residual[5]+residual[6]+residual[7]});
        if(a[0]!=line_conflict(b)||a[1]!=std::max(a[0],m+old.residual(v))||a[2]<a[1]||a[1]<base||(a[2]-m)&1)throw std::logic_error("fusion mismatch");
        std::array<int,8> demand{};for(int i=0;i<8;++i)demand[i]=residual[i]/2;
        auto c=closure.evaluate(b,demand);int closed=c.pairs<0?-1:m+2*c.pairs;
        if(closed>=0&&closed<a[2])throw std::logic_error("closure weaker than fusion");
        return Eval{base,a[2],closed,c.choices};};
    std::cout<<"cohort,n,baseline_mean,fusion_mean,closure_or_fusion_mean,gain_vs_base,gain_vs_fusion,max_gain_vs_fusion,skipped,mean_choices,max_choices,baseline_seconds,audit_seconds\n";
    for(auto [name,cases]:{std::pair{"exact12",&exact},std::pair{"korf50",&korf},std::pair{"own_uniform100",&uniform},std::pair{"uniform10000",&random}}){
        std::vector<int> base;auto t=Clock::now();for(auto& [b,d]:*cases)base.push_back(h(b));double bs=std::chrono::duration<double>(Clock::now()-t).count();
        uint64_t sb=0,sf=0,sc=0,gb=0,gf=0,skip=0,choices=0,maxchoices=0;int mx=0;size_t i=0;t=Clock::now();
        for(auto& [b,d]:*cases){auto a=calc(b);if(a.base!=base[i++])throw std::logic_error("reference bound");int c=a.closed<0?a.fused:a.closed;if(d>=0&&c>d)throw std::logic_error("admissibility");skip+=a.closed<0;sb+=a.base;sf+=a.fused;sc+=c;gb+=c>a.base;gf+=c>a.fused;mx=std::max(mx,c-a.fused);choices+=a.choices;maxchoices=std::max(maxchoices,a.choices);}
        std::cout<<name<<','<<cases->size()<<','<<double(sb)/cases->size()<<','<<double(sf)/cases->size()<<','<<double(sc)/cases->size()<<','<<gb<<','<<gf<<','<<mx<<','<<skip<<','<<double(choices)/cases->size()<<','<<maxchoices<<','<<bs<<','<<std::chrono::duration<double>(Clock::now()-t).count()<<'\n';
    }
    uint64_t edges=0,skipped_edges=0;
    for(auto& [b,d]:exact){auto a=calc(b);int z=blank(b);for(int k=0;k<4;++k){int q=neighbor(z,k);if(q<0)continue;auto c=b;std::swap(c[z],c[q]);auto v=calc(c);if(a.closed<0||v.closed<0)++skipped_edges;else if(std::abs(a.closed-v.closed)>1)throw std::logic_error("edge consistency");++edges;}}
    if(edges!=141084)throw std::logic_error("edge coverage");std::cerr<<"PASS edges="<<edges<<" skipped_edges="<<skipped_edges<<'\n';
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
