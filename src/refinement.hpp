#pragma once
#include "puzzle.hpp"
#include <chrono>
#include <unordered_map>
#include <functional>
namespace p24 {
using RefineClock=std::chrono::steady_clock;
// Exact bounded search between two states along a feasible solution.
inline bool shortcut(Board board,const Board& target,int limit,RefineClock::time_point deadline,uint64_t cap,std::string& result,uint64_t& expanded){
    Board pos{};for(int p=0;p<N;++p)pos[target[p]]=p;
    int initial=0;for(int p=0;p<N;++p)if(board[p]!=BLANK)initial+=md(p,pos[board[p]]);
    if(initial>limit)return false;
    std::string path;uint64_t local=0;bool stop=false;
    for(int bound=initial;bound<=limit;bound+=2){
        std::unordered_map<Key,int,Hash> seen;
        std::function<bool(int,int,int,int)> dfs=[&](int z,int prev,int g,int h){
            if(g+h>bound)return false;
            if(h==0&&board==target){result=path;return true;}
            if(local>=cap||((local&63)==0&&RefineClock::now()>=deadline)){stop=true;return false;}
            auto k=pack(board);auto it=seen.find(k);if(it!=seen.end()&&it->second<=g)return false;
            seen[k]=g;++local;++expanded;
            for(int m=0;m<4;++m){if(prev>=0&&m==(prev^1))continue;int p=neighbor(z,m);if(p<0)continue;int t=board[p];int next=h+md(z,pos[t])-md(p,pos[t]);std::swap(board[z],board[p]);path+=LABEL[m];bool ok=dfs(p,m,g+1,next);path.pop_back();std::swap(board[z],board[p]);if(ok)return true;if(stop)return false;}
            return false;
        };
        if(dfs(blank(board),-1,0,initial))return true;
        if(stop)return false;
    }return false;
}
inline std::string refine_path(const Board& start,std::string path,RefineClock::time_point deadline,uint64_t& expanded){
    if(!replay(start,path))throw std::logic_error("invalid refinement input");
    bool changed=true;
    while(changed&&RefineClock::now()<deadline){
        changed=false;
        std::vector<Board> states{start};Board b=start;int z=blank(b);
        for(char c:path){int m=int(std::find(LABEL,LABEL+4,c)-LABEL);int p=neighbor(z,m);std::swap(b[z],b[p]);z=p;states.push_back(b);}
        struct Window {int a,b,excess;};std::vector<Window> candidates;
        for(int width:{8,12,16,20,24,30,36})for(int a=0;a+width<=int(path.size());a+=2){
            int end=a+width;Board target{};for(int p=0;p<N;++p)target[states[end][p]]=p;
            int h=0;for(int p=0;p<N;++p)if(states[a][p]!=BLANK)h+=md(p,target[states[a][p]]);
            if(width-h>=2)candidates.push_back({a,end,width-h});
        }
        std::sort(candidates.begin(),candidates.end(),[](auto a,auto b){return a.excess!=b.excess?a.excess>b.excess:(a.b-a.a)<(b.b-b.a);});
        for(auto w:candidates){if(RefineClock::now()>=deadline)break;std::string better;
            if(shortcut(states[w.a],states[w.b],w.b-w.a-2,deadline,2000,better,expanded)){
                path.replace(w.a,w.b-w.a,better);changed=true;break;
            }
        }
    }
    if(!replay(start,path))throw std::logic_error("invalid refined path");
    return path;
}
}
