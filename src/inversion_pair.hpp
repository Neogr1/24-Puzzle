#pragma once
#include "puzzle.hpp"
namespace p24 {
// ID counts real-tile inversions in row order and transposed row order.
// Every move changes only one of the two counts by -4,-2,0,2,4.
struct InversionPair{
    int row=0,col=0;
    static int axis(const Board& b,bool tr){
        uint32_t seen=0;int count=0;
        for(int i=0;i<N;++i){
            int t=b[tr?transpose(i):i];if(t==BLANK)continue;
            if(tr)t=transpose(t);
            count+=std::popcount(seen&(~0u<<unsigned(t+1)));seen|=1u<<unsigned(t);
        }
        return count;
    }
    static InversionPair from(const Board& b){return {axis(b,false),axis(b,true)};}
    int value()const{return (row+3)/4+(col+3)/4;}
    // Board is the parent. from is the moved tile, to is the old blank.
    InversionPair after(const Board& b,int from,int to)const{
        InversionPair child=*this;
        bool tr=std::abs(from-to)==1;
        int a=tr?transpose(from):from,c=tr?transpose(to):to,t=tr?transpose(b[from]):b[from];
        int less=0;
        for(int p=std::min(a,c)+1;p<std::max(a,c);++p){int x=b[tr?transpose(p):p];if(tr)x=transpose(x);less+=x<t;}
        int delta=(2*less-4)*(a>c?1:-1);
        (tr?child.col:child.row)+=delta;
        return child;
    }
};
}
