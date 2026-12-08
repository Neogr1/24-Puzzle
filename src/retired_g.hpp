#pragma once
#include <cstdint>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>
namespace p24 {
// Only a workspace-local certificate of a previously dominated/closed prefix.
// A collision may forget information; it must never create a false hit.
template<class Key,class Hash> class RetiredG {
    struct Entry {Key key{}; uint32_t g=UINT32_MAX;};
    std::vector<Entry> entries;
public:
    explicit RetiredG(unsigned bits=0){if(bits&& (bits<4||bits>22))throw std::invalid_argument("retired cache bits");if(bits)entries.resize(size_t(1)<<bits);}
    bool enabled()const{return !entries.empty();}
    size_t bytes()const{return entries.size()*sizeof(Entry);}
    uint32_t get(const Key& key)const{if(entries.empty())return UINT32_MAX;const auto& e=entries[Hash{}(key)&(entries.size()-1)];return e.g!=UINT32_MAX&&e.key==key?e.g:UINT32_MAX;}
    // Return 0 unchanged, 1 new/updated, 2 different-key replacement.
    unsigned remember(const Key& key,uint32_t g){if(entries.empty())return 0;if(g==UINT32_MAX)throw std::invalid_argument("retired g sentinel");auto& e=entries[Hash{}(key)&(entries.size()-1)];if(e.g!=UINT32_MAX&&e.key==key){if(e.g<=g)return 0;e.g=g;return 1;}unsigned changed=e.g==UINT32_MAX?1:2;e={key,g};return changed;}
};
}
