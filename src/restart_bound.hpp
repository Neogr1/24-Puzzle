#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>
namespace p24 {
// A bounded direct-mapped cache of unconditional state lower bounds.
// Full keys are checked; eviction can only lose information.
template<class Key,class Hash> class RestartBoundCache {
    struct Entry {Key key{};uint16_t bound=0;};
    std::vector<Entry> slots;
public:
    explicit RestartBoundCache(unsigned bits){if(bits<1||bits>24)throw std::invalid_argument("restart cache bits");slots.resize(size_t(1)<<bits);}
    int get(const Key& key)const{const auto& e=slots[Hash{}(key)&(slots.size()-1)];return e.bound&&e.key==key?e.bound:0;}
    bool raise(const Key& key,int value){if(value<=0||value>65535)throw std::invalid_argument("restart cache bound");auto& e=slots[Hash{}(key)&(slots.size()-1)];if(e.bound&&e.key==key&&e.bound>=value)return false;e={key,uint16_t(value)};return true;}
    size_t bytes()const{return slots.size()*sizeof(Entry);}
};
}
