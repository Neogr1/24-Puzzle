#pragma once
#include <array>
#include <cstdint>
#include <stdexcept>
namespace p24 {
template<class Key> struct FullSearchRecord {
    Key state;uint32_t pred,depth;uint16_t estimate;uint8_t direction;bool active;uint8_t blank;std::array<uint8_t,3> root_info;
    FullSearchRecord()=default;
    FullSearchRecord(Key k,uint32_t p,uint32_t g,uint16_t h,uint8_t m,bool o,uint8_t z,std::array<uint8_t,3> t):state(k),pred(p),depth(g),estimate(h),direction(m),active(o),blank(z),root_info(t){}
    Key key()const{return state;} uint32_t parent()const{return pred;} uint32_t g()const{return depth;} uint16_t h()const{return estimate;} uint8_t move()const{return direction;} bool open()const{return active;} uint8_t blank_pos()const{return blank;} auto tracked()const{return root_info;}
    void set_parent(uint32_t p){pred=p;} void set_h(uint16_t h){estimate=h;} void set_open(bool o){active=o;} void set_tracked(std::array<uint8_t,3> t){root_info=t;}
};
template<class Key,unsigned IdBits=25> struct PackedSearchRecord {
    static_assert(IdBits==25||IdBits==26);
    static constexpr unsigned G_BITS=50-IdBits;
    static constexpr uint32_t ID_MASK=(1u<<IdBits)-1,G_MASK=(1u<<G_BITS)-1,H_MASK=511;
    static constexpr uint64_t KEY_MASK=(uint64_t(1)<<61)-1;
    static constexpr uint64_t OPEN=uint64_t(1)<<61;
    Key state{};uint64_t meta=0;
    PackedSearchRecord()=default;
    PackedSearchRecord(Key k,uint32_t p,uint32_t g,uint16_t h,uint8_t m,bool o,uint8_t z,std::array<uint8_t,3> t):state(k){
        if((k.hi&~KEY_MASK)||g>G_MASK||h>H_MASK||z>=25||(p!=UINT32_MAX&&p>=ID_MASK)||(p==UINT32_MAX?m!=255:m>=4))throw std::invalid_argument("packed search record range");
        set_tracked(t);state.hi|=uint64_t(z&7)<<61;
        meta=uint64_t(p==UINT32_MAX?ID_MASK:p)|(uint64_t(g)<<IdBits)|(uint64_t(h)<<50)|(uint64_t(m&3)<<59)|(o?OPEN:0)|(uint64_t(z>>3)<<62);
    }
    Key key()const{auto k=state;k.hi&=KEY_MASK;return k;}
    uint32_t parent()const{uint32_t p=meta&ID_MASK;return p==ID_MASK?UINT32_MAX:p;}
    uint32_t g()const{return (meta>>IdBits)&G_MASK;}
    uint16_t h()const{return (meta>>50)&H_MASK;}
    uint8_t move()const{return parent()==UINT32_MAX?255:uint8_t((meta>>59)&3);}
    bool open()const{return meta&OPEN;}
    uint8_t blank_pos()const{return uint8_t((state.hi>>61)|((meta>>62)<<3));}
    std::array<uint8_t,3> tracked()const{return {};}
    void set_parent(uint32_t p){if(p!=UINT32_MAX&&p>=ID_MASK)throw std::invalid_argument("packed parent range");meta=(meta&~uint64_t(ID_MASK))|(p==UINT32_MAX?ID_MASK:p);}
    void set_h(uint16_t h){if(h>H_MASK)throw std::invalid_argument("packed h range");meta=(meta&~(uint64_t(H_MASK)<<50))|(uint64_t(h)<<50);}
    void set_open(bool o){meta=o?(meta|OPEN):(meta&~OPEN);}
    void set_tracked(std::array<uint8_t,3> t){if(t[0]||t[1]||t[2])throw std::invalid_argument("packed record excludes root tracking");}
};
}
