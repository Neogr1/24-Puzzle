#pragma once
#include "puzzle.hpp"
#include "hard_rank_linear.hpp"
#include <stdexcept>
namespace p24 {
// Preserve 24-byte records. Rank is a quantized learned residual, not a bound.
struct RankedBeamNode {
    Key key{};uint32_t parent=UINT32_MAX;uint32_t meta=0;
    RankedBeamNode()=default;
    RankedBeamNode(Key k,uint32_t p,unsigned h,unsigned z,unsigned move,unsigned rank=0):key(k),parent(p),meta(0){
        if(h>511||z>=25||(move>3&&move!=255)||rank>32767)throw std::logic_error("beam record overflow");
        meta=h|(z<<9)|((move==255?7:move)<<14)|(rank<<17);
    }
    unsigned h()const{return meta&511;}
    unsigned z()const{return (meta>>9)&31;}
    unsigned move()const{auto v=(meta>>14)&7;return v==7?255:v;}
    unsigned rank()const{return meta>>17;}
};
static_assert(sizeof(RankedBeamNode)==24);
inline unsigned beam_rank(int md0,int lc,int h,int misplaced,int blank_pos){
    double x=hard_rank_cheap(md0,lc,h,misplaced,md(blank_pos,BLANK));
    if(!(x>=0&&x<127.99))throw std::logic_error("beam rank overflow");
    return unsigned(x*256+.5);
}
}
