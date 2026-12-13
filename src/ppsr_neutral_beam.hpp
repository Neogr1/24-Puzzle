#pragma once
#include "ppsr_overlap.hpp"
#include <chrono>
#include <unordered_set>
namespace p24::ppsr {
using NeutralClock=std::chrono::steady_clock;
struct NeutralStats{uint64_t expanded=0,generated=0,duplicate=0,unique=0,discarded=0,depth=0,strict_calls=0;};
class NeutralTrie {
    struct Node{std::array<uint32_t,4> edge{};std::vector<std::string> out;};
    std::array<std::vector<Node>,N> roots;
    size_t edges_=0;
    void add(int z,const std::string& a,const std::string& b){
        if(z<0||z>=N||a.empty()||a.size()>12||a.size()!=b.size()||a==b||word_perm(z,a)!=word_perm(z,b))throw std::logic_error("neutral rule");
        auto& t=roots[z];uint32_t at=0;
        for(char m:a){unsigned k=symbol(m);if(!t[at].edge[k]){t[at].edge[k]=uint32_t(t.size());t.emplace_back();}at=t[at].edge[k];}
        auto& v=t[at].out;if(std::find(v.begin(),v.end(),b)==v.end()){v.push_back(b);++edges_;}
    }
public:
    explicit NeutralTrie(const std::string& file){
        for(auto& t:roots)t.emplace_back();
        std::ifstream f(file);if(!f)throw std::runtime_error("neutral file");
        int z;std::string a,b;while(f>>z>>a>>b){add(z,a,b);add(z,b,a);}
        if(!f.eof()||!edges_)throw std::logic_error("neutral parse");
    }
    size_t size()const{return edges_;}
    template<class F> void neighbors(const Board& b,const std::string& p,NeutralClock::time_point end,F&& f)const{
        int z=blank(b);
        for(size_t i=0;i<p.size();++i){
            if(NeutralClock::now()>=end)return;
            const auto& t=roots[z];uint32_t at=0;
            for(size_t j=i;j<p.size()&&j-i<12;++j){
                at=t[at].edge[symbol(p[j])];if(!at)break;
                for(const auto& r:t[at].out){
                    if(NeutralClock::now()>=end)return;
                    auto q=p;q.replace(i,j-i+1,r);
                    if(!f(std::move(q)))return;
                }
            }
            z=neighbor(z,symbol(p[i]));if(z<0)throw std::logic_error("neutral walk");
        }
    }
};
inline uint64_t word_hash(const std::string& s){
    uint64_t h=14695981039346656037ULL;
    for(unsigned char c:s){h^=c;h*=1099511628211ULL;}
    h^=h>>30;h*=0xbf58476d1ce4e5b9ULL;h^=h>>27;h*=0x94d049bb133111ebULL;return h^(h>>31);
}
// Same-length graph search. All neutral edges are verified exact
// permutations; strict rewrites are applied independently at each vertex.
// Bounded breadth layers retain a deterministic hash-diverse subset.
inline std::string neutral_search(const Board& b,const std::string& seed,const LongTrie& strict,const NeutralTrie* neutral,
    unsigned maxlen,unsigned maxdepth,size_t width,NeutralClock::time_point end,NeutralStats& ns){
    if(!replay(b,seed))throw std::logic_error("seed");
    LongStats ls;++ns.strict_calls;
    auto best=strict.rewrite(b,seed,maxlen,false,ls);
    if(!neutral||!maxdepth||NeutralClock::now()>=end)return best;
    // Work at the original length. A strict gain never gets discarded:
    // return the shortest witnessed path even if the beam is truncated.
    std::vector<std::string> layer{seed},next;
    std::unordered_set<std::string> seen{seed};
    constexpr size_t max_seen=8192;
    for(unsigned d=1;d<=maxdepth&&!layer.empty()&&NeutralClock::now()<end&&seen.size()<max_seen;++d){
        next.clear();ns.depth=d;
        for(const auto& p:layer){
            if(NeutralClock::now()>=end||seen.size()>=max_seen)break;
            ++ns.expanded;
            neutral->neighbors(b,p,end,[&](std::string q){
                ++ns.generated;
                if(!seen.insert(q).second){++ns.duplicate;return true;}
                ++ns.unique;
                LongStats st;++ns.strict_calls;
                auto r=strict.rewrite(b,q,maxlen,false,st);
                if(r.size()<best.size())best=std::move(r);
                next.push_back(std::move(q));
                return seen.size()<max_seen&&NeutralClock::now()<end;
            });
        }
        if(next.size()>width){
            auto better=[](const std::string& a,const std::string& b){auto x=word_hash(a),y=word_hash(b);return x!=y?x<y:a<b;};
            std::nth_element(next.begin(),next.begin()+width,next.end(),better);
            ns.discarded+=next.size()-width;next.resize(width);
        }
        layer.swap(next);
    }
    if(!replay(b,best)||best.size()>seed.size()||(seed.size()-best.size())%2)throw std::logic_error("neutral witness");
    return best;
}
}
