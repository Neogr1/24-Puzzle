#include "component_rank.hpp"
#include <algorithm>
#include <cstdlib>
#include <deque>
#include <iostream>
#include <random>
#include <unordered_map>
#include <unordered_set>
using namespace p24;
static int md(int a,int b){return std::abs(a/5-b/5)+std::abs(a%5-b%5);}
int main(){
    std::cout<<"k,layouts,disconnected,abstract_states,slots,nibble_bytes,metadata_bytes\n";
    for(int k=1;k<=7;++k){ComponentRank idx(k);std::cout<<k<<','<<idx.layout_count()<<','<<idx.disconnected_count()<<','<<idx.abstract_count()<<','<<idx.slots()<<','<<(idx.slots()+1)/2<<','<<idx.metadata_bytes()<<'\n';}
    const int k=3;ComponentRank idx(k);ComponentNibbles packed(idx.slots());
    std::vector<uint8_t> d(1u<<20,255);std::deque<unsigned> q;unsigned root=(24u<<15)|(0u<<10)|(1u<<5)|5u;d[root]=0;q.push_back(root);
    while(!q.empty()){unsigned s=q.front();q.pop_front();int z=s>>15;for(int j=0;j<25;++j){if(md(z,j)!=1)continue;unsigned u=(s&32767)|(unsigned(j)<<15);int cost=0;for(int shift=0;shift<15;shift+=5)if(int((s>>shift)&31)==j){u=(u&~(31u<<shift))|(unsigned(z)<<shift);cost=1;break;}if(d[u]>d[s]+cost){d[u]=d[s]+cost;if(cost)q.push_back(u);else q.push_front(u);}}}
    std::vector<uint8_t> base(32768,255);for(unsigned i=0;i<d.size();++i)if(d[i]<base[i&32767])base[i&32767]=d[i];
    std::unordered_map<uint64_t,std::pair<unsigned,int>> used;std::unordered_map<uint64_t,int> escapes;size_t checked=0,overrides=0,max_residual=0;
    for(unsigned i=0;i<d.size();++i){if(d[i]==255)continue;++checked;unsigned id=i&32767;int b=base[id],v=d[i];auto slot=idx.slot(id,i>>15);if(ComponentRank::absent(slot)){if(b!=v)throw std::logic_error("connected distance mismatch");continue;}auto [it,inserted]=used.emplace(slot,std::pair{id,v});if(!inserted&&it->second!=std::pair{id,v})throw std::logic_error("slot collision");auto code=ComponentNibbles::encode(b,v);packed.set(slot,code);if(code==15)escapes[slot]=v;overrides+=v>b;max_residual=std::max(max_residual,size_t(v-b));}
    for(unsigned i=0;i<d.size();++i){if(d[i]==255)continue;unsigned id=i&32767;int v=base[id];auto slot=idx.slot(id,i>>15);if(!ComponentRank::absent(slot)){auto c=packed.get(slot);v=c==15?escapes.at(slot):ComponentNibbles::decode(v,c);}if(v!=d[i])throw std::logic_error("roundtrip mismatch");}
    if(checked!=25u*24*23*22||used.size()!=idx.slots())throw std::logic_error("coverage mismatch");
    // Synthetic high residuals must escape, not truncate; exercise 32-bit+ slot IDs via seven-tile metadata.
    if(ComponentNibbles::encode(5,35)!=15||ComponentNibbles::encode(6,34)!=14)throw std::logic_error("escape mismatch");
    ComponentRank seven(7);std::mt19937 rng(2407);std::array<int,25> a{};for(int i=0;i<25;++i)a[i]=i;uint64_t maxslot=0;size_t sampled=0;
    for(int t=0;t<100000;++t){std::shuffle(a.begin(),a.end(),rng);uint64_t id=0;for(int i=0;i<7;++i)id=(id<<5)|a[i];auto s=seven.slot(id,a[7]);if(!ComponentRank::absent(s)){if(s>=seven.slots())throw std::logic_error("seven slot overflow");maxslot=std::max(maxslot,s);++sampled;}}
    std::cerr<<"PASS exact_states="<<checked<<" slots="<<used.size()<<" override_lookups="<<overrides<<" max_residual="<<max_residual<<" escapes="<<escapes.size()<<" seven_sampled="<<sampled<<" seven_max_slot="<<maxslot<<'\n';
}
