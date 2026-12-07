#include "component_codec.hpp"
#include <iostream>
#include <random>
using namespace p24;
static uint32_t rank_reference(uint64_t id,int k){uint32_t used=0,r=0;for(int i=0;i<k;++i){unsigned p=(id>>(5*(k-1-i)))&31;if(p>=25||(used&(1u<<p)))throw std::logic_error("invalid unrank");r=r*(25-i)+p-std::popcount(used&((1u<<p)-1));used|=1u<<p;}return r;}
int main(){
    uint64_t checked=0;std::mt19937 rng(2408);
    for(int k=1;k<=7;++k){uint64_t n=1;for(int i=0;i<k;++i)n*=25-i;uint64_t trials=k<=4?n:1000000;
        for(uint64_t j=0;j<trials;++j){uint32_t r=k<=4?uint32_t(j):uint32_t(uint64_t(rng())%n);if(rank_reference(component_unrank(r,k),k)!=r)throw std::logic_error("rank mismatch");++checked;}
        if(rank_reference(component_unrank(uint32_t(n-1),k),k)!=n-1)throw std::logic_error("last rank mismatch");
    }
    std::cout<<"rank_roundtrips="<<checked<<'\n';
    std::vector<unsigned> reference(100003);for(size_t s=0;s<reference.size();++s)if(rng()%3==0)reference[s]=1+rng()%127;
    for(unsigned w=2;w<=4;++w){ComponentCodec c(reference.size(),w);for(size_t s=0;s<reference.size();++s)if(reference[s])c.set(s,reference[s]);c.seal();for(size_t s=0;s<reference.size();++s)if(c.get(s)!=reference[s])throw std::logic_error("codec mismatch");std::cout<<"width="<<w<<" checked="<<reference.size()<<" escapes="<<c.escapes()<<" bytes="<<c.bytes()<<'\n';}
    ComponentCodec c(1,3);c.set(0,7);bool rejected=false;try{c.set(0,8);}catch(const std::logic_error&){rejected=true;}if(!rejected)throw std::logic_error("duplicate accepted");c.seal();if(c.get(0)!=7)throw std::logic_error("escape changed");
}
