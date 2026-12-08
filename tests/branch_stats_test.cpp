#include "branch_stats.hpp"
#include <array>
#include <iostream>
using p24::BranchCounts;
int main(){BranchCounts all;uint64_t checks=0;for(int z=0;z<25;++z){unsigned d=BranchCounts::degree(z),actual=0;for(int q:{z-5,z+5,z-1,z+1})actual+=q>=0&&q<25&&((q/5==z/5)||q%5==z%5);if(d!=actual)return 1;for(bool parent:{false,true}){unsigned n=d-parent;for(unsigned a=0;a<=n;++a)for(unsigned b=0;b<=n-a;++b)for(unsigned c=0;c<=n-a-b;++c){BranchCounts x;x.add(z,parent,a,b,c,n-a-b-c);if(!x.valid())return 2;all.add(z,parent,a,b,c,n-a-b-c);++checks;}}}if(!all.valid())return 3;BranchCounts bad;bad.add(0,true,0,0,0,0);if(bad.valid())return 4;std::cout<<"PASS checks="<<checks<<" expanded="<<all.expanded<<" legal="<<all.legal<<"\n";}
