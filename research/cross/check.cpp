#include "second.hpp"
#include <iostream>
int main(){
    p24::Second r;
    p24::Board b;
    unsigned char meta[3];
    while(std::cin.read((char*)meta,3)){
        if(!std::cin.read((char*)b.data(),25)||!p24::valid(b)||meta[0]>=25)return 2;
        int value=r(b,meta[0],meta[1],meta[2]);
        std::cout.write((char*)&value,sizeof(value));
    }
}
