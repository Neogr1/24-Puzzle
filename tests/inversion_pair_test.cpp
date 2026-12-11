#include "inversion_pair.hpp"
#include <unordered_map>
#include <random>
#include <iostream>
using namespace p24;
int slow(const Board& b,bool tr){int count=0;for(int i=0;i<N;++i)for(int j=i+1;j<N;++j){int a=b[tr?transpose(i):i],c=b[tr?transpose(j):j];if(a==BLANK||c==BLANK)continue;if(tr){a=transpose(a);c=transpose(c);}count+=a>c;}return count;}
int main(){
    size_t checked=0;
    auto verify=[&](const Board& b,int exact){
        auto v=InversionPair::from(b);if(v.row!=slow(b,false)||v.col!=slow(b,true)||v.row%2||v.col%2||(exact>=0&&v.value()>exact))throw std::logic_error("ID root");
        int z=blank(b);for(int m=0;m<4;++m){int p=neighbor(z,m);if(p<0)continue;auto c=b;std::swap(c[z],c[p]);auto a=v.after(b,p,z),r=InversionPair::from(c);if(a.row!=r.row||a.col!=r.col||std::abs(v.value()-a.value())>1)throw std::logic_error("ID update");++checked;}
    };
    std::vector<std::pair<Board,int>> q{{goal(),0}};std::unordered_map<Key,int,Hash> seen{{pack(goal()),0}};
    for(size_t i=0;i<q.size();++i){auto [b,d]=q[i];verify(b,d);if(d==12)continue;int z=blank(b);for(int m=0;m<4;++m){int p=neighbor(z,m);if(p<0)continue;auto c=b;std::swap(c[z],c[p]);if(seen.emplace(pack(c),d+1).second)q.emplace_back(c,d+1);}}
    size_t exact_edges=checked;std::mt19937 rng(241211);auto b=goal();int n=10000,id_stronger=0;double md_sum=0,id_sum=0;
    for(int i=0;i<n;++i){std::shuffle(b.begin(),b.end(),rng);if(!solvable(b)){auto a=std::find(b.begin(),b.end(),0),c=std::find(b.begin(),b.end(),1);std::iter_swap(a,c);}verify(b,-1);int d=manhattan(b),v=InversionPair::from(b).value();md_sum+=d;id_sum+=v;id_stronger+=v>d;}
    std::cout<<"PASS "<<q.size()<<" exact states, "<<exact_edges<<" exact-neighborhood edges, "<<n<<" uniform states, "<<checked-exact_edges<<" uniform edges; MD mean "<<md_sum/n<<", ID mean "<<id_sum/n<<", ID>MD "<<id_stronger<<'\n';
}
