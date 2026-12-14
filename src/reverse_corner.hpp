#pragma once
#include "puzzle.hpp"
namespace p24::reverse_corner {
inline bool corner(int p){return (p/5==0||p/5==4)&&(p%5==0||p%5==4);}
inline constexpr int rotate(int p,unsigned k){while(k--)p=(p%5)*5+4-p/5;return p;}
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
// Internal fast variant for a valid board with blank at a known corner.
// No parity/validity scan in the hot loop; audit against normalize().
inline constexpr auto rotation_map=[]{
    std::array<std::array<uint8_t,N>,4> a{};
    for(unsigned k=0;k<4;++k)for(int p=0;p<N;++p)a[k][p]=uint8_t(rotate(p,k));
    return a;
}();
inline Board normalized_fast(const Board& b,int z){
    unsigned k=0;while(rotation_map[k][z]!=BLANK)++k;
    const auto& rot=rotation_map[k];Board out{};
    for(int p=0;p<N;++p)out[rot[b[p]]]=rot[p];
    return out;
}
// Unique nearest corner for distance <=1. Probe only these states.
inline int near_distance(int z){return std::min(z/5,4-z/5)+std::min(z%5,4-z%5);}
template<class H> int near_lower(Board b,int z,const H& h){
    const int c=(z/5<2?0:20)+(z%5<2?0:4),cost=md(z,c);
    if(cost>1)throw std::logic_error("near corner radius");
    if(cost)std::swap(b[z],b[c]);
    return h(normalized_fast(b,c))-cost;
}
struct Checkpoint{Board board;size_t cut;bool found;};
inline Checkpoint first(const Board& start,const std::string& path,size_t cap=12){
    auto b=start;
    for(size_t i=0;i<=path.size()&&i<=cap;++i){
        if(corner(blank(b)))return {b,i,true};
        if(i<path.size())step(b,move_id(path[i]));
    }
    return {b,0,false};
}
}
