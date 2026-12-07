#pragma once
#include "pdb.hpp"
#include "dual_pdb.hpp"
#include <chrono>
#include <deque>
#include <sstream>
#include <unordered_set>
namespace p24 {
inline void dual_audit(const Heuristic& h,const std::string& path,int depth,bool mix=false){
    if(h.pdbs.empty()||path.empty()||depth<0||depth>14)throw std::invalid_argument("dual-audit requires PDB, corpus and --steps 0..14");
    std::vector<DualPartition> dual;for(const auto& p:h.pdbs)dual.emplace_back(p.groups);
    auto reverse=[&](const Board& b){
        int v=0;Board tr{};if(h.symmetry)for(int i=0;i<N;++i)tr[transpose(i)]=transpose(b[i]);
        for(size_t i=0;i<h.pdbs.size();++i){
            const auto& p=h.pdbs[i];auto lookup=[&](size_t g,U64 id,int d,int z){return p.lookup(g,id,d,z);};
            v=std::max(v,dual[i].eval(b,blank(b),p.groups,lookup));
            if(h.symmetry)v=std::max(v,dual[i].eval(tr,blank(tr),p.groups,lookup));
        }return v;
    };
    std::deque<std::pair<Board,int>> q{{goal(),0}};std::unordered_set<Key,Hash> seen{pack(goal())};
    size_t gains=0,mixed_gains=0;
    while(!q.empty()){
        auto [b,d]=q.front();q.pop_front();int a=h(b),v=reverse(b);
        if(std::max(a,v)>d)throw std::logic_error("dual shallow exact bound violation");
        gains+=v>a;if(mix){int m=h.dual_mixed_bound(b);if(std::max(a,m)>d||std::max(a,m)<std::max(a,v))throw std::logic_error("mixed exact bound mismatch");mixed_gains+=m>std::max(a,v);}if(d==depth)continue;
        int z=blank(b);for(int m=0;m<4;++m){int j=neighbor(z,m);if(j<0)continue;Board c=b;std::swap(c[z],c[j]);if(seen.insert(pack(c)).second)q.emplace_back(c,d+1);}
    }
    std::cerr<<"exact_states="<<seen.size()<<" improved="<<gains<<" mixed_improved="<<mixed_gains<<'\n';
    std::ifstream input(path);if(!input)throw std::runtime_error("cannot open dual audit corpus");
    std::unordered_set<int> ids;std::string line;
    std::cout<<"case,known_optimal,regular,dual,combined,gain,regular_ns,dual_ns";if(mix)std::cout<<",mixed,mixed_gain,mixed_ns";std::cout<<'\n';
    while(std::getline(input,line)){
        if(line.empty()||line[0]=='#')continue;
        std::istringstream row(line);int id,d;Board b{};
        if(!(row>>id>>d)||!ids.insert(id).second)throw std::runtime_error("bad or duplicate audit row");
        for(auto& t:b){int x;if(!(row>>x)||x<0||x>=N)throw std::runtime_error("bad audit tile");t=uint8_t(x);}
        if(!solvable(b))throw std::runtime_error("bad audit board");
        auto t0=std::chrono::steady_clock::now();int a=h(b);auto t1=std::chrono::steady_clock::now();
        int v=reverse(b);auto t2=std::chrono::steady_clock::now();int c=std::max(a,v);
        if(d>=0&&c>d)throw std::logic_error("dual corpus bound violation");
        std::cout<<id<<','<<d<<','<<a<<','<<v<<','<<c<<','<<c-a<<','<<std::chrono::duration_cast<std::chrono::nanoseconds>(t1-t0).count()<<','<<std::chrono::duration_cast<std::chrono::nanoseconds>(t2-t1).count();if(mix){int m=std::max(a,h.dual_mixed_bound(b));auto t3=std::chrono::steady_clock::now();if(m<c||(d>=0&&m>d))throw std::logic_error("mixed corpus bound mismatch");std::cout<<','<<m<<','<<m-c<<','<<std::chrono::duration_cast<std::chrono::nanoseconds>(t3-t2).count();}std::cout<<'\n';
    }
    if(ids.empty())throw std::runtime_error("empty dual corpus");
}
}
