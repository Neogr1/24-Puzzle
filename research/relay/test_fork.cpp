// PDB-backed regression test for the actual width schedule in arm 36.
#define RELATIVE_BEAM_LIBRARY
#define RELATIVE_SHARED
#include "../relative_beam.cpp"
#include "../neighbors/edge.hpp"
#include "fork.hpp"
#include <iostream>

struct Independent {
    const FastEdge& rank;
    int operator()(const Board& b,int z,int a,int c)const{return rank(b,z,a,c);}
    int limit(int d,int w)const{return d<56?w:w/4;}
};

int main(){
    Pdb pdb("6666","db",true,true,false,0,true);
    Atlas atlas(pdb);
    FastEdge rank(mix_edge(EdgeRank(),EdgeRank("research/neighbors/easy.txt"),3));
    Independent plain{rank};
    const auto end=Clock::time_point::max();
    auto check=[&](const Board& b,int upper){
        auto a=run<true>(atlas,b,8192,0,24,upper,end,&plain);
        auto c=run<true>(atlas,b,8192,0,0,upper,end,&plain);
        auto f=fork_reverse(atlas,b,8192,upper,end,rank,56);
        auto expected=a.moves;
        if(!c.moves.empty()&&(expected.empty()||c.moves.size()<expected.size()))expected=c.moves;
        if(expected!=f.moves||(!expected.empty()&&!replay(b,expected))||
           f.expanded>a.expanded+c.expanded)throw std::logic_error("fork mismatch");
        return f;
    };
    auto b=goal();
    std::swap(b[23],b[24]);
    if(check(b,181).moves!="R"||!check(b,1).moves.empty())return 1;
    int count=0;
    for(std::string line;std::getline(std::cin,line);){
        std::istringstream in(line);
        for(auto& x:b){int t;if(!(in>>t)||t<0||t>=25)return 2;x=t;}
        if(!solvable(b)||b==goal())return 2;
        if(!fork_reverse(atlas,b,8192,181,Clock::time_point::min(),rank,56).moves.empty())return 1;
        auto first=check(b,181);
        if(first.moves.empty()||first.moves.size()<=56)return 1;
        check(b,int(first.moves.size()));
        ++count;
    }
    if(!count)return 2;
    std::cout<<"PASS short, deadline, independent vs fork on "<<count<<" boards at two bounds\n";
}
