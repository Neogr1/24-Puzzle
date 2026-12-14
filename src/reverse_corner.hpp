#pragma once
#include "puzzle.hpp"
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
inline Board transform(const Board& board,const Board& target,unsigned k){
    Board label{},out{};
    for(int p=0;p<N;++p)label[target[p]]=uint8_t(rotate(p,k));
    for(int p=0;p<N;++p)out[rotate(p,k)]=label[board[p]];
    return out;
}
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
inline Checkpoint first(const Board& start,const std::string& path,size_t cap=12){
    auto b=start;
    for(size_t i=0;i<=path.size()&&i<=cap;++i){
        if(corner(blank(b)))return {b,i,true};
        if(i<path.size())step(b,move_id(path[i]));
    }
    return {b,0,false};
}
}
