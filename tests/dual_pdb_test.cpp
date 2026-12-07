#include "dual_pdb.hpp"
#include <algorithm>
#include <cassert>
#include <deque>
#include <iostream>
#include <random>
#include <string>
#include <unordered_map>
using B=std::array<uint8_t,25>;
using G=std::vector<std::vector<int>>;
static int md(int a,int b){return std::abs(a/5-b/5)+std::abs(a%5-b%5);}
static const auto adj=[](){std::array<std::vector<int>,25> a;for(int i=0;i<25;++i)for(int j=0;j<25;++j)if(md(i,j)==1)a[i].push_back(j);return a;}();
static int blank(const B& b){return std::find(b.begin(),b.end(),24)-b.begin();}
static std::string key(const B& b){return {reinterpret_cast<const char*>(b.data()),25};}
// Independent explicit-blank 0-1 BFS, 3 tracked tiles. Dense 5-bit fields.
static std::vector<uint8_t> make(const std::vector<int>& g){
    std::vector<uint8_t> d(1u<<20,255);unsigned start=24;for(int t:g)start=(start<<5)|t;
    std::deque<unsigned> q{start};d[start]=0;
    while(!q.empty()){unsigned s=q.front();q.pop_front();int z=s>>15;
        for(int j:adj[z]){unsigned u=(s&32767)|(unsigned(j)<<15);int cost=0;
            for(int sh=0;sh<15;sh+=5)if(int((s>>sh)&31)==j){u=(u&~(31u<<sh))|(unsigned(z)<<sh);cost=1;break;}
            if(d[u]>d[s]+cost){d[u]=d[s]+cost;if(cost)q.push_back(u);else q.push_front(u);}
        }
    }return d;
}
int main(){
    G groups={{0,1,2},{3,4,5},{6,7,8},{9,10,11},{12,13,14},{15,16,17},{18,19,23},{20,21,22}};
    p24::DualPartition dual(groups);std::vector<std::vector<uint8_t>> tables;for(auto& g:groups)tables.push_back(make(g));
    auto lookup=[&](size_t g,uint64_t id,int md0,int z){int v=tables[g][(unsigned(z)<<15)|id];if(v==255||v<md0)throw std::logic_error("invalid lookup");return v;};
    auto eval=[&](const B& b){int z=blank(b);int reg=0;B pos{};for(int i=0;i<25;++i)pos[b[i]]=i;
        for(size_t g=0;g<groups.size();++g){unsigned id=0;int m=0;for(int t:groups[g]){id=(id<<5)|pos[t];m+=md(t,pos[t]);}reg+=lookup(g,id,m,z);}
        return std::pair{reg,std::max(reg,dual.eval(b,z,groups,lookup))};};
    B goal{};for(int i=0;i<25;++i)goal[i]=i;
    std::deque<std::pair<B,int>> q{{goal,0}};std::unordered_map<std::string,int> seen{{key(goal),0}};
    size_t improved=0;long gain=0;int maxgain=0;
    auto check=[&](const B& b,int bound){auto [r,d]=eval(b);if(d>bound||r>d)throw std::logic_error("inadmissible");improved+=d>r;gain+=d-r;maxgain=std::max(maxgain,d-r);};
    while(!q.empty()){auto [b,depth]=q.front();q.pop_front();check(b,depth);if(depth==12)continue;int z=blank(b);for(int j:adj[z]){B t=b;std::swap(t[z],t[j]);if(seen.emplace(key(t),depth+1).second)q.emplace_back(t,depth+1);}}
    std::cout<<"exact_states="<<seen.size()<<" improved="<<improved<<" gain_sum="<<gain<<" max_gain="<<maxgain<<'\n';
    improved=0;gain=0;maxgain=0;std::mt19937 rng(2406);
    for(int i=0;i<1000;++i){B b=goal;int z=24,prev=-1;for(int step=0;step<160;++step){auto a=adj[z];if(prev>=0)a.erase(std::find(a.begin(),a.end(),prev));int j=a[rng()%a.size()];std::swap(b[z],b[j]);prev=z;z=j;}check(b,160);}
    std::cout<<"walk_states=1000 improved="<<improved<<" gain_sum="<<gain<<" max_gain="<<maxgain<<'\n';
}
