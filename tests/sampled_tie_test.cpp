#include "sampled_tie.hpp"
#include <random>
#include <numeric>
#include <stdexcept>
#include <iostream>
#include <limits>
using namespace p24;
int main(){std::mt19937 rng(241208);uint64_t changed=0;for(int i=0;i<100000;++i){size_t n=1+rng()%128,k=rng()%20;std::vector<uint32_t> a(n);std::iota(a.begin(),a.end(),0);std::shuffle(a.begin(),a.end(),rng);std::vector<double> s(n);for(auto& x:s)x=rng()%9==0?std::numeric_limits<double>::infinity():double(rng()%8);auto b=a;auto best=a.back();for(size_t j=1;j<std::min(k,n);++j)if(s[a[n-1-j]]<s[best])best=a[n-1-j];bool result=sampled_tie(a,k,[&](uint32_t id){return s[id];});if(a.back()!=best||result!=(best!=b.back()))throw std::logic_error("selection");changed+=result;std::sort(a.begin(),a.end());std::sort(b.begin(),b.end());if(a!=b)throw std::logic_error("lost id");}std::cout<<"PASS checks=100000 changed="<<changed<<'\n';}
