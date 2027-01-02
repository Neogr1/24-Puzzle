#include <algorithm>
#include <array>
#include <limits>
#include <stdexcept>
#include <vector>
#include "../research/cross/policy.hpp"
#include "../research/consensus/schedule.hpp"

namespace fixture {
using Board=std::array<int,1>;
// Opposite orders make the secondary picks unambiguous. Check the
// reconstructed two PDB sums while scoring each eligible node.
struct FastEdge {
    int sign;
    int operator()(const Board& b,int z,int a,int c)const{
        if(z!=3||a!=10||c!=26)throw std::logic_error("bad cached values");
        return sign*b[0];
    }
};
#include "../research/consensus/quota.hpp"
struct Node{
    Board b;
    int score,hash,z=3;
    struct {int v[2][4]={{1,2,3,4},{5,6,7,8}};} groups{};
};
void check_layer(int depth,int divisor,std::vector<int> expected){
    FastEdge up{1},down{-1};
    Quota q{up,down,divisor};
    std::vector<Node> nodes;
    for(int i=11;i>=0;--i)nodes.push_back({{i},i,i});
    q.diversify(nodes,0,depth,8);
    std::sort(nodes.begin(),nodes.end(),[](const auto& a,const auto& b){
        return a.score!=b.score?a.score<b.score:a.hash<b.hash;
    });
    for(int i=0;i<8;++i)if(nodes[i].b[0]!=expected[i])throw std::logic_error("bad survivors");
}
}

void check_plan(int seed,int narrow,int wide,Pass first,int promoted,bool wide_first=false){
    std::vector<Pass> plan;
    schedule_rescues(seed,narrow,wide,[&](Pass p,int=181,int=1){plan.push_back(p);},wide_first);
    auto same=[](Pass a,Pass b){return a.m==b.m && a.w==b.w && a.f==b.f && a.p==b.p;};
    if(plan.empty()||!same(plan.front(),first)||!same(plan.at(promoted),compact[12]))
        throw std::logic_error("bad order");
    if(wide_first){
        auto index=[&](int j){
            return std::find_if(plan.begin(),plan.end(),[&](Pass a){return same(a,compact[j]);});
        };
        if(index(8)+1!=index(seed==wide?14:13) || index(8)+2!=index(9))
            throw std::logic_error("wrong wide pass");
    }
    for(Pass p:compact){
        if(std::count_if(plan.begin(),plan.end(),[&](Pass a){return same(a,p);})!=1)
            throw std::logic_error("missing or repeated restart");
    }
}
int main(){
    using fixture::check_layer;
    check_layer(13,8,{0,1,2,3,4,5,6,7});
    check_layer(14,8,{0,1,2,3,4,5,6,11});
    check_layer(51,2,{0,1,2,3,11,10,9,8});
    check_layer(52,8,{0,1,2,3,4,5,6,7});
    check_layer(35,0,{0,1,2,3,4,5,6,7});
    check_plan(110,108,108,{16,0,0,8192},1);
    check_plan(109,109,109,{16,0,0,8192},15);
    check_plan(114,112,110,{12,-8,0,8192},17);
    check_plan(100,100,100,compact[0],15);
    check_plan(100,100,100,compact[0],16,true);
    check_plan(110,110,108,{16,0,0,8192},15,true);
    check_plan(114,112,112,{12,-8,0,8192},2,true);
}
