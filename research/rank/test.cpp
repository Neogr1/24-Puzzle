#include "local.hpp"
#include <iostream>
int main(){
    p24::LocalRank rank;
    unsigned char meta[3];p24::Board b;
    while(std::cin.read((char*)meta,3)){
        if(!std::cin.read((char*)b.data(),25)||!p24::valid(b)||meta[0]>=25)return 2;
        int v=rank(b,meta[0],meta[1],meta[2]);
        std::cout.write((char*)&v,sizeof(v));
    }
}
