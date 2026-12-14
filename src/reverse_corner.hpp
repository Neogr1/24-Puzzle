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
struct Bridge {Board board;std::string prefix;};
inline Bridge nearest(const Board& b){
    int z=blank(b),best=0;
    for(int c:{4,20,24})if(md(z,c)<md(z,best))best=c;
    Bridge out{b,{}};
    for(bool horizontal:{true,false}){
        while((horizontal?blank(out.board)%5:blank(out.board)/5)!=(horizontal?best%5:best/5)){
            int at=blank(out.board);
            int m=horizontal?(at%5<best%5?1:0):(at/5<best/5?3:2);
            step(out.board,m);out.prefix+=LABEL[m];
        }
    }
    return out;
}
// Loop erasure preserves endpoint exactly, including nonlocal repeats.
inline std::string erase_cycles(Board b,const std::string& word){
    std::vector<Key> states{pack(b)};
    std::unordered_map<Key,size_t,Hash> index{{states.front(),0}};
    std::string out;
    for(char ch:word){
        step(b,move_id(ch));auto k=pack(b);auto it=index.find(k);
        if(it==index.end()){out+=ch;index.emplace(k,states.size());states.push_back(k);}
        else{
            const size_t at=it->second;
            while(states.size()>at+1){index.erase(states.back());states.pop_back();}
            out.resize(at);
        }
    }
    return out;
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
