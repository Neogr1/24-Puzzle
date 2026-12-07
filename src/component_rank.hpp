#pragma once
#include <array>
#include <bit>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>
namespace p24 {
// Colexicographic occupancy rank + Lehmer permutation rank. Connected layouts
// need no supplement; disconnected ones reserve one slot per blank component.
class ComponentRank {
    static constexpr uint32_t full=(1u<<25)-1;
    static constexpr uint64_t missing=UINT64_MAX;
    struct Layout {uint32_t offset;std::array<uint8_t,25> ordinal;uint8_t count;};
    std::array<std::array<uint32_t,8>,26> choose{};
    std::array<uint32_t,25> adj{};
    std::vector<Layout> layouts;
    int k;uint32_t fact=1;uint32_t component_slots=0,disconnected=0;uint64_t all_components=0;
    uint32_t occupancy_rank(uint32_t mask)const{
        uint32_t r=0;unsigned i=1;while(mask){unsigned p=std::countr_zero(mask);mask&=mask-1;r+=choose[p][i++];}return r;
    }
    uint32_t flood(uint32_t free,uint32_t seed)const{
        uint32_t seen=seed,pending=seed;while(pending){unsigned p=std::countr_zero(pending);pending&=pending-1;uint32_t a=adj[p]&free&~seen;seen|=a;pending|=a;}return seen;
    }
public:
    explicit ComponentRank(int n):k(n){
        if(k<1||k>7)throw std::invalid_argument("component rank requires 1..7 tiles");
        for(int i=0;i<=25;++i){choose[i][0]=1;for(int j=1;j<=7&&j<=i;++j)choose[i][j]=choose[i-1][j-1]+choose[i-1][j];}
        for(int i=1;i<=k;++i)fact*=i;
        for(int i=0;i<25;++i)for(int j=0;j<25;++j)if((i/5==j/5&&(i==j+1||i+1==j))||(i%5==j%5&&(i==j+5||i+5==j)))adj[i]|=1u<<j;
        layouts.reserve(choose[25][k]);
        for(uint32_t occ=(1u<<k)-1;occ<=full;){
            if(occupancy_rank(occ)!=layouts.size())throw std::logic_error("colex rank mismatch");
            Layout a{};a.offset=component_slots;a.ordinal.fill(255);uint32_t free=full^occ;
            while(free){uint32_t c=flood(free,free&-free);free^=c;for(uint32_t x=c;x;x&=x-1)a.ordinal[std::countr_zero(x)]=a.count;++a.count;}
            all_components+=a.count;if(a.count>1){component_slots+=a.count;++disconnected;}layouts.push_back(a);
            uint32_t low=occ&-occ,next=occ+low;if(next>full)break;occ=next|(((next^occ)>>2)/low);
        }
        if(layouts.size()!=choose[25][k])throw std::logic_error("layout count mismatch");
    }
    uint64_t slot(uint64_t id,int blank,uint32_t* component_mask=nullptr)const{
        std::array<unsigned,7> pos{};uint32_t occ=0;
        if(blank<0||blank>=25||id>>(5*k))throw std::invalid_argument("bad component query");
        for(int i=0;i<k;++i){unsigned p=(id>>(5*(k-1-i)))&31;if(p>=25||(occ&(1u<<p)))throw std::invalid_argument("bad component positions");pos[i]=p;occ|=1u<<p;}
        if(occ&(1u<<blank))throw std::invalid_argument("blank overlaps tile");
        const auto& a=layouts[occupancy_rank(occ)];
        if(component_mask){*component_mask=0;for(int p=0;p<25;++p)if(a.ordinal[p]==a.ordinal[blank])*component_mask|=1u<<p;}
        if(a.count==1)return missing;
        uint32_t perm=0;for(int i=0;i<k;++i){unsigned smaller=0;for(int j=i+1;j<k;++j)smaller+=pos[j]<pos[i];perm=perm*(k-i)+smaller;}
        return uint64_t(a.offset+a.ordinal[blank])*fact+perm;
    }
    static bool absent(uint64_t s){return s==missing;}
    size_t layout_count()const{return layouts.size();}
    size_t disconnected_count()const{return disconnected;}
    uint64_t abstract_count()const{return all_components*fact;}
    uint64_t slots()const{return uint64_t(component_slots)*fact;}
    size_t metadata_bytes()const{return layouts.capacity()*sizeof(Layout)+sizeof(choose)+sizeof(adj);}
};
// Four-bit exact (distance-base)/2; code 15 is an escape. Escapes are
// stored separately by a future writer; this primitive rejects silent loss.
class ComponentNibbles {
    std::vector<uint8_t> data;uint64_t count;
public:
    explicit ComponentNibbles(uint64_t n):data((n+1)/2,0),count(n){}
    void set(uint64_t s,unsigned code){if(s>=count||code>15)throw std::out_of_range("component nibble");unsigned shift=(s&1)*4;data[s/2]=uint8_t((data[s/2]&~(15u<<shift))|(code<<shift));}
    unsigned get(uint64_t s)const{if(s>=count)throw std::out_of_range("component nibble");return (data[s/2]>>((s&1)*4))&15;}
    static unsigned encode(int base,int exact){if(base<0||exact<base||exact>=255||((exact-base)&1))throw std::invalid_argument("invalid distance residual");return unsigned((exact-base)/2)>=15?15:unsigned((exact-base)/2);}
    static int decode(int base,unsigned c){if(c>=15)throw std::logic_error("escape requires exact overflow table");return base+2*int(c);}
    size_t bytes()const{return data.size();}
};
}
