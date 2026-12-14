#pragma once
#include "puzzle.hpp"
#include <unordered_map>
namespace p24::reverse_corner {
inline bool corner(int p){return (p/5==0||p/5==4)&&(p%5==0||p%5==4);}
inline int rotate(int p,unsigned k){while(k--)p=(p%5)*5+4-p/5;return p;}
inline int move_rotate(int m,unsigned k){
    int q=rotate(neighbor(12,m),k);
    for(int a=0;a<4;++a)if(neighbor(12,a)==q)return a;
    throw std::logic_error("rotate move");
}
inline int move_id(char ch){int m=int(std::find(LABEL,LABEL+4,ch)-LABEL);if(m>=4)throw std::invalid_argument("move");return m;}
inline void step(Board& b,int m){int z=blank(b),q=neighbor(z,m);if(q<0)throw std::logic_error("illegal corner step");std::swap(b[z],b[q]);}
struct Problem{Board board;unsigned rotation;};
inline Problem normalize(const Board& target){
    if(!valid(target)||!corner(blank(target)))throw std::invalid_argument("reverse corner target");
    unsigned k=0;while(rotate(blank(target),k)!=BLANK){if(++k==4)throw std::logic_error("corner rotation");}
    Board label{},reversed{};
    for(int p=0;p<N;++p)label[target[p]]=uint8_t(rotate(p,k));
    for(int p=0;p<N;++p)reversed[rotate(p,k)]=label[p];
    if(!solvable(reversed))throw std::logic_error("reverse solvability");
    return {reversed,k};
}
// Original target->goal word becomes reverse problem->canonical goal.
inline std::string to_reverse(const std::string& suffix,unsigned k){
    std::string out;out.reserve(suffix.size());
    for(auto it=suffix.rbegin();it!=suffix.rend();++it)out+=LABEL[move_rotate(move_id(*it)^1,k)];
    return out;
}
inline std::string from_reverse(const std::string& word,unsigned k){return to_reverse(word,(4-k)%4);}
inline Board shifted(Board b,int target,bool horizontal_first){
    auto axis=[&](bool horizontal){
        while((horizontal?blank(b)%5:blank(b)/5)!=(horizontal?target%5:target/5)){
            int z=blank(b);int m=horizontal?(z%5<target%5?1:0):(z/5<target/5?3:2);step(b,m);
        }
    };
    axis(horizontal_first);axis(!horizontal_first);return b;
}
// d(b)>=d(shifted)-k. Reversal+rotation+labeling is an exact graph
// isometry on a corner-blank target; do not use unadjusted shifted h.
template<class H> int lower(const Board& b,const H& h){
    int best=0;
    for(int p:{0,4,20,24}){
        int cost=md(blank(b),p);
        auto a=shifted(b,p,true),c=shifted(b,p,false);
        best=std::max(best,h(normalize(a).board)-cost);
        if(c!=a)best=std::max(best,h(normalize(c).board)-cost);
    }
    return best;
}
struct Checkpoint{Board board;size_t cut;bool found;};
// Union graph of legal witness walks. The shortest path may switch
// between witnesses more than once, or traverse an edge in reverse.
inline std::string route_union(const Board& start,const std::vector<std::string>& words){
    struct Node {std::array<size_t,4> next;Node(){next.fill(SIZE_MAX);}};
    std::unordered_map<Key,size_t,Hash> ids;
    std::vector<Node> nodes;
    auto id=[&](const Board& b){
        auto [it,inserted]=ids.emplace(pack(b),nodes.size());
        if(inserted)nodes.emplace_back();
        return it->second;
    };
    const auto root=id(start);
    for(const auto& word:words){
        auto b=start;auto u=root;
        for(char ch:word){
            int m=move_id(ch);step(b,m);auto v=id(b);
            nodes[u].next[m]=v;nodes[v].next[m^1]=u;u=v;
        }
        if(b!=goal())throw std::logic_error("route union witness");
    }
    const auto target=ids.at(pack(goal()));
    std::vector<size_t> parent(nodes.size(),SIZE_MAX),queue{root};
    std::vector<uint8_t> move(nodes.size());
    parent[root]=root;
    for(size_t i=0;i<queue.size()&&parent[target]==SIZE_MAX;++i){
        auto u=queue[i];
        for(int m=0;m<4;++m){
            auto v=nodes[u].next[m];
            if(v==SIZE_MAX||parent[v]!=SIZE_MAX)continue;
            parent[v]=u;move[v]=uint8_t(m);queue.push_back(v);
        }
    }
    if(parent[target]==SIZE_MAX)throw std::logic_error("route union disconnected");
    std::string out;
    for(auto u=target;u!=root;u=parent[u])out+=LABEL[move[u]];
    std::reverse(out.begin(),out.end());
    if(!replay(start,out))throw std::logic_error("route union replay");
    return out;
}
template<class H> Checkpoint select(const Board& start,const std::string& path,size_t cap,const H& h,unsigned& tested,int& chosen_slack){
    auto b=start;Checkpoint best{start,0,false};chosen_slack=-1;
    for(size_t i=0;i<=path.size()&&i<=cap;++i){
        if(corner(blank(b))){
            ++tested;
            int slack=int(path.size()-i)-h(normalize(b).board);
            if(slack<0)throw std::logic_error("reverse checkpoint bound");
            // No shortening possible when suffix lower equals its witness.
            // Prefer tighter positive gap; ties prefer the earlier cut.
            if(slack>0&&(!best.found||slack<chosen_slack)){
                best={b,i,true};chosen_slack=slack;
            }
        }
        if(i<path.size()&&i<cap)step(b,move_id(path[i]));
    }
    return best;
}
inline Checkpoint first(const Board& start,const std::string& path,size_t cap=12){
    auto b=start;
    for(size_t i=0;i<=path.size()&&i<=cap;++i){
        if(corner(blank(b)))return {b,i,true};
        if(i<path.size())step(b,move_id(path[i]));
    }
    return {b,0,false};
}
}
