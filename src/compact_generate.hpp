#pragma once
#include "pdb.hpp"
#include <deque>
#include <functional>
#include "packed_visited.hpp"

namespace p24 {
// Rank the occupied-cell subset by a bitmap + word prefix. Each layout
// stores the free-space component ordinal at every unoccupied cell.
class ComponentLayouts {
    static constexpr uint32_t FULL=(1u<<N)-1;
    struct Layout {
        std::array<uint32_t,8> masks{};
        std::array<uint8_t,N> bits{};
    };
    std::vector<uint64_t> bitmap;
    std::vector<uint32_t> prefix;
    std::vector<Layout> layouts;
public:
    unsigned max_components=0;
    explicit ComponentLayouts(int k){
        if(k<1||k>7)throw std::invalid_argument("component layout size must be 1..7");
        bitmap.assign((1u<<N)/64,0);
        uint32_t adj[N]{};
        for(int p=0;p<N;++p)for(int m=0;m<4;++m){int q=neighbor(p,m);if(q>=0)adj[p]|=1u<<q;}
        auto flood=[&](uint32_t free,uint32_t seed){
            uint32_t reached=seed,pending=seed;
            while(pending){int p=std::countr_zero(pending);pending&=pending-1;
                auto add=adj[p]&free&~reached;reached|=add;pending|=add;}
            return reached;
        };
        // Increasing fixed-popcount masks (Gosper's enumeration).
        for(uint32_t occ=(1u<<k)-1;occ<(1u<<N);){
            bitmap[occ>>6]|=uint64_t(1)<<(occ&63);
            Layout layout;uint32_t free=FULL^occ;unsigned ordinal=0;
            while(free){
                if(ordinal>=8)throw std::logic_error("component code exceeds one byte");
                uint32_t mask=flood(free,free&-free);free^=mask;
                layout.masks[ordinal]=mask;
                for(auto x=mask;x;x&=x-1)layout.bits[std::countr_zero(x)]=uint8_t(1u<<ordinal);
                ++ordinal;
            }
            max_components=std::max(max_components,ordinal);layouts.push_back(layout);
            uint32_t low=occ&-occ,next=occ+low;
            if(next>=(1u<<N))break;
            occ=next|(((next^occ)>>2)/low);
        }
        prefix.resize(bitmap.size()+1);
        for(size_t i=0;i<bitmap.size();++i)prefix[i+1]=prefix[i]+std::popcount(bitmap[i]);
        if(prefix.back()!=layouts.size())throw std::logic_error("component layout count mismatch");
    }
    const Layout& at(uint32_t occ)const{
        uint64_t bit=uint64_t(1)<<(occ&63),word=bitmap[occ>>6];
        if(!(word&bit))throw std::logic_error("invalid occupancy layout");
        return layouts[prefix[occ>>6]+std::popcount(word&(bit-1))];
    }
    size_t count()const{return layouts.size();}
    size_t bytes()const{return bitmap.capacity()*8+prefix.capacity()*4+layouts.capacity()*sizeof(Layout);}
};
// Five-byte frontier encoding: 35-bit ordered tile positions, 3-bit
// component ordinal. Chunked deque avoids vector capacity doubling.
struct CompactPdbState {
    std::array<uint8_t,5> data{};
    explicit CompactPdbState(U64 value){for(int i=0;i<5;++i)data[i]=uint8_t(value>>(8*i));}
    U64 value()const{U64 v=0;for(int i=0;i<5;++i)v|=U64(data[i])<<(8*i);return v;}
};
static_assert(sizeof(CompactPdbState)==5);
using CompactOverrideSink=std::function<void(U64,uint32_t,uint8_t,uint8_t)>;
inline std::vector<uint8_t> generate_compact(const std::vector<int>& group,ZeroAware* extra=nullptr,
    const CompactOverrideSink& sink={},bool pack_seen=false,uint64_t* expanded_out=nullptr,int goal_blank=BLANK){
    const int k=group.size(),bits=5*k;
    if(k<1||k>7)throw std::invalid_argument("compact generator supports 1..7 tiles");
    if(k==7&&extra)throw std::invalid_argument("seven-tile zero-aware archive requires a wider rank encoding");
    if(extra&&sink)throw std::invalid_argument("choose a sparse archive or streaming sink");
    if(extra)*extra=ZeroAware{};
    uint32_t adj[N]{};for(int p=0;p<N;++p)for(int m=0;m<4;++m){int q=neighbor(p,m);if(q>=0)adj[p]|=1u<<q;}
    const U64 mask=(U64(1)<<bits)-1;size_t n=entries(k);
    ComponentLayouts layouts(k);
    std::cerr<<"compact layouts="<<layouts.count()<<" max_components="<<layouts.max_components
             <<" layout_bytes="<<layouts.bytes()<<" dense_bytes="<<2*n<<'\n';
    progress("preparing","allocate");
    std::vector<uint8_t> dist(n,255),seen(pack_seen?0:n,0);
    PackedVisited packed(pack_seen?n:0,layouts.max_components);
    auto visited=[&](size_t i){return pack_seen?packed.get(i):seen[i];};
    auto mark=[&](size_t i,uint8_t flag){if(pack_seen)packed.mark(i,flag);else seen[i]|=flag;};
    std::cerr<<"visited_bytes="<<(pack_seen?packed.bytes():seen.size())<<'\n';
    U64 goal_id=0;uint32_t occupied=0;
    for(int tile:group){goal_id=(goal_id<<5)|tile;occupied|=1u<<tile;}
    if(goal_blank<0||goal_blank>=N) throw std::invalid_argument("goal blank");
    uint8_t flag=layouts.at(occupied).bits[goal_blank];
    if(!flag)throw std::logic_error("blank overlaps pattern");
    size_t r=rank(goal_id,k);dist[r]=0;mark(r,flag);
    std::deque<CompactPdbState> cur,next;
    cur.emplace_back(goal_id|(U64(std::countr_zero(unsigned(flag)))<<bits));
    size_t filled=1,peak_frontier=1;uint64_t expanded=0;int depth=0;
    // Hard guard for the initial seven-tile pilot. Frontier storage itself
    // cannot exceed 3.25 GB of payload, apart from deque overhead.
    constexpr size_t FRONTIER_LIMIT=650000000;
    while(!cur.empty()&&(extra||sink||filled<n)){
        if(depth>=253)throw std::runtime_error("compact PDB distance overflow");
        size_t layer_total=cur.size(),layer_done=0;
        while(!cur.empty()){
            if(progress_enabled&&((layer_done&262143)==0))progress("preparing","bfs",
                {{"filled",static_cast<long long>(filled)},{"entries",static_cast<long long>(n)},
                 {"depth",depth},{"frontier",static_cast<long long>(layer_total)},
                 {"layer_done",static_cast<long long>(layer_done)},{"layer_total",static_cast<long long>(layer_total)}});
            U64 state=cur.front().value();cur.pop_front();++layer_done;++expanded;
            U64 id=state&mask;unsigned p[7];uint32_t occ=0;
            for(int i=0;i<k;++i){p[i]=(id>>(5*i))&31;occ|=1u<<p[i];}
            uint32_t blanks=layouts.at(occ).masks[state>>bits];
            if(!blanks)throw std::logic_error("invalid frontier component");
            for(int i=0;i<k;++i){
                unsigned from=p[i];uint32_t dst=adj[from]&blanks;
                while(dst){
                    unsigned to=std::countr_zero(dst);dst&=dst-1;
                    U64 child=(id&~(U64(31)<<(5*i)))|(U64(to)<<(5*i));
                    size_t idx=rank(child,k);
                    const auto& layout=layouts.at(occ^(1u<<from)^(1u<<to));
                    uint8_t f=layout.bits[from];if(!f)throw std::logic_error("invalid child component");
                    if(visited(idx)&f)continue;
                    mark(idx,f);unsigned ordinal=std::countr_zero(unsigned(f));
                    if(dist[idx]==255){dist[idx]=uint8_t(depth+1);++filled;}
                    else if(depth+1>dist[idx]){
                        if(extra)extra->records.push_back(ZeroAware::record(uint32_t(idx),layout.masks[ordinal],uint8_t(depth+1)));
                        if(sink)sink(child,layout.masks[ordinal],dist[idx],uint8_t(depth+1));
                    }
                    next.emplace_back(child|(U64(ordinal)<<bits));
                    peak_frontier=std::max(peak_frontier,cur.size()+next.size());
                    if(peak_frontier>FRONTIER_LIMIT)throw std::runtime_error("compact generator frontier safety limit reached");
                }
            }
        }
        ++depth;cur.swap(next);
        if(progress_enabled||k==7)std::cerr<<"compact depth="<<depth<<" filled="<<filled<<'/'<<n<<" frontier="<<cur.size()<<'\n';
    }
    if(filled!=n)throw std::runtime_error("incomplete compact PDB");
    progress("preparing","bfs_done",{{"filled",static_cast<long long>(filled)},{"entries",static_cast<long long>(n)},{"depth",depth}});
    if(extra){progress("preparing","sort_overrides");std::sort(extra->records.begin(),extra->records.end());extra->index(n);}
    std::cerr<<"compact generated="<<filled<<" expanded="<<expanded<<" peak_frontier="<<peak_frontier
             <<" frontier_payload_bytes="<<5*peak_frontier<<'\n';
    if(expanded_out)*expanded_out=expanded;
    return dist;
}
inline void test_compact_generator(){
    ComponentLayouts seven(7);
    if(seven.count()!=480700||seven.max_components!=6)throw std::logic_error("seven-tile occupancy enumeration mismatch");
    ZeroAware a,b;
    auto x=generate({0,1,5},&a),y=generate_compact({0,1,5},&b);
    if(x!=y||a.records!=b.records)throw std::logic_error("compact generator differs from original");
    std::cout<<"PASS compact PDB generator, seven-tile occupancy layouts="<<seven.count()
             <<" max_components="<<seven.max_components<<'\n';
}
}
