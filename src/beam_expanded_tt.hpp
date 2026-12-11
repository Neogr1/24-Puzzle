#pragma once
#include <cstdint>
#include <vector>
#include <algorithm>
#include <stdexcept>
namespace p24 {
// Bounded exact-key cache of expanded states. Collisions only forget entries.
// Clear logically per beam pass: a previous pass may have dropped useful children.
template<class Key,class Hash> class BeamExpandedTT {
    struct Entry{Key key{};uint16_t depth=0,epoch=0;};
    std::vector<Entry> slots;
    uint16_t epoch=0;
public:
    explicit BeamExpandedTT(unsigned bits):slots(bits>=1&&bits<=24?size_t(1)<<bits:0){
        if(slots.empty())throw std::invalid_argument("beam TT bits 1..24");
    }
    void begin_pass(){
        if(++epoch==0){std::fill(slots.begin(),slots.end(),Entry{});epoch=1;}
    }
    bool contains(Key key,unsigned depth)const{
        const auto& e=slots[Hash{}(key)&(slots.size()-1)];
        return epoch!=0&&e.epoch==epoch&&e.key==key&&e.depth<=depth;
    }
    bool remember(Key key,unsigned depth){
        if(!epoch||depth>65535)throw std::logic_error("beam TT epoch/depth");
        auto& e=slots[Hash{}(key)&(slots.size()-1)];
        bool replacement=e.epoch==epoch&&!(e.key==key);
        if(e.epoch==epoch&&e.key==key&&e.depth<=depth)return false;
        e={key,uint16_t(depth),epoch};return replacement;
    }
    size_t bytes()const{return slots.size()*sizeof(Entry);}
};
}
