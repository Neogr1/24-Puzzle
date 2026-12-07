#include "dual_pdb.hpp"
#include "dual_cover.hpp"
#include <algorithm>
#include <cassert>
#include <deque>
#include <iostream>
#include <random>
#include <string>
#include <tuple>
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
    // Exhaustive reference over all subsets of both sides on seeded small covers.
    std::mt19937 crng(245);for(int trial=0;trial<10000;++trial){
        std::vector<p24::DualResidual> a,b;std::array<int,8> labels{0,1,2,3,4,5,6,7};
        for(int i=0;i<4;++i)a.push_back({3u<<(2*i),int(crng()%8)});
        std::shuffle(labels.begin(),labels.end(),crng);for(int i=0;i<4;++i)b.push_back({(1u<<labels[2*i])|(1u<<labels[2*i+1]),int(crng()%8)});
        int ref=0;for(unsigned m=0;m<256;++m){uint32_t used=0;int v=0;bool ok=true;for(int i=0;i<8;++i)if(m&(1u<<i)){auto e=i<4?a[i]:b[i-4];if(used&e.tiles){ok=false;break;}used|=e.tiles;v+=e.value;}if(ok)ref=std::max(ref,v);}
        if(p24::mixed_dual_residual(a,b)!=ref)throw std::logic_error("mixed cover mismatch");
    }
    G groups={{0,1,2},{3,4,5},{6,7,8},{9,10,11},{12,13,14},{15,16,17},{18,19,23},{20,21,22}};
    p24::DualPartition dual(groups);std::vector<std::vector<uint8_t>> tables;for(auto& g:groups)tables.push_back(make(g));
    auto lookup=[&](size_t g,uint64_t id,int md0,int z){int v=tables[g][(unsigned(z)<<15)|id];if(v==255||v<md0)throw std::logic_error("invalid lookup");return v;};
    dual.prepare_correction(groups,lookup);
    auto eval=[&](const B& b){int z=blank(b);int reg=0;int mdtotal=0;std::vector<p24::DualResidual> rr,dd;B pos{};for(int i=0;i<25;++i)pos[b[i]]=i;
        for(size_t g=0;g<groups.size();++g){unsigned id=0;int m=0;for(int t:groups[g]){id=(id<<5)|pos[t];m+=md(t,pos[t]);}int v=lookup(g,id,m,z);reg+=v;mdtotal+=m;uint32_t mask=0;for(int t:groups[g])mask|=1u<<t;rr.push_back({mask,v-m});}
        int gated=dual.eval(b,z,groups,lookup),corrected=dual.eval_corrected(b,z,groups,lookup);if(corrected<gated)throw std::logic_error("correction weakened bound");dd=dual.residuals(b,z,groups,lookup);int mix=mdtotal+p24::mixed_dual_residual(rr,dd);return std::tuple{reg,std::max(reg,gated),std::max(reg,corrected),mix};};
    B goal{};for(int i=0;i<25;++i)goal[i]=i;
    std::deque<std::pair<B,int>> q{{goal,0}};std::unordered_map<std::string,int> seen{{key(goal),0}};
    size_t improved=0;long gain=0;int maxgain=0;size_t correction_improved=0;long correction_gain=0;int correction_max=0;size_t mix_improved=0;long mix_gain=0;int mix_max=0;
    auto check=[&](const B& b,int bound){auto [r,d,c,m]=eval(b);if(m>bound||m<c||c>bound||d>c||r>d)throw std::logic_error("inadmissible");improved+=d>r;gain+=d-r;maxgain=std::max(maxgain,d-r);correction_improved+=c>d;correction_gain+=c-d;correction_max=std::max(correction_max,c-d);mix_improved+=m>c;mix_gain+=m-c;mix_max=std::max(mix_max,m-c);};
    while(!q.empty()){auto [b,depth]=q.front();q.pop_front();check(b,depth);if(depth==12)continue;int z=blank(b);for(int j:adj[z]){B t=b;std::swap(t[z],t[j]);if(seen.emplace(key(t),depth+1).second)q.emplace_back(t,depth+1);}}
    std::cout<<"exact_states="<<seen.size()<<" improved="<<improved<<" gain_sum="<<gain<<" max_gain="<<maxgain<<" correction_improved="<<correction_improved<<" correction_gain="<<correction_gain<<" correction_max="<<correction_max<<" mix_improved="<<mix_improved<<" mix_gain="<<mix_gain<<" mix_max="<<mix_max<<'\n';
    improved=0;gain=0;maxgain=0;correction_improved=0;correction_gain=0;correction_max=0;mix_improved=0;mix_gain=0;mix_max=0;std::mt19937 rng(2406);
    for(int i=0;i<10000;++i){B b=goal;int z=24,prev=-1;for(int step=0;step<160;++step){auto a=adj[z];if(prev>=0)a.erase(std::find(a.begin(),a.end(),prev));int j=a[rng()%a.size()];std::swap(b[z],b[j]);prev=z;z=j;}check(b,160);}
    std::cout<<"walk_states=10000 improved="<<improved<<" gain_sum="<<gain<<" max_gain="<<maxgain<<" correction_improved="<<correction_improved<<" correction_gain="<<correction_gain<<" correction_max="<<correction_max<<" mix_improved="<<mix_improved<<" mix_gain="<<mix_gain<<" mix_max="<<mix_max<<'\n';
}
