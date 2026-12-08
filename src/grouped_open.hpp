#pragma once
#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <unordered_map>
#include <vector>
#include "sampled_tie.hpp"
#include "grouped_priority.hpp"

namespace p24 {
// All records with the same (g,h) have exactly the same weighted score.
// One heap entry per nonempty bucket; IDs within each bucket are LIFO,
// matching the original larger-ID tie break. Stale IDs are cleaned by caller.
class GroupedOpen {
    struct Bucket {
        double f;
        uint32_t g;
        uint16_t h;
        bool operator<(const Bucket& b)const{
            return f!=b.f?f>b.f:h!=b.h?h>b.h:g>b.g;
        }
    };
    std::unordered_map<uint64_t,std::vector<uint32_t>> ids;
    std::vector<Bucket> heap;
    double weight=1;
    int target=-1;
    size_t count=0;
    static uint64_t key(uint32_t g,uint16_t h){return (uint64_t(g)<<16)|h;}
public:
    bool empty()const{return heap.empty();}
    size_t size()const{return count;}
    size_t buckets()const{return heap.size();}
    void push(uint32_t id,uint32_t g,uint16_t h){
        auto [it,created]=ids.try_emplace(key(g,h));
        it->second.push_back(id);++count;
        if(created){
            heap.push_back({grouped_priority(g,h,weight,target),g,h});
            std::push_heap(heap.begin(),heap.end());
        }
    }
    template<class Score> bool prefer(size_t n,Score score){
        if(heap.empty())return false;
        const auto& b=heap.front();return sampled_tie(ids.at(key(b.g,b.h)),n,score);
    }
    uint32_t top()const{
        const auto& b=heap.front();
        return ids.at(key(b.g,b.h)).back();
    }
    void pop(){
        const auto& b=heap.front();
        auto it=ids.find(key(b.g,b.h));
        it->second.pop_back();--count;
        if(it->second.empty()){
            ids.erase(it);
            std::pop_heap(heap.begin(),heap.end());heap.pop_back();
        }
    }
    void reweight(double w,int bound=-1){
        if(target==bound&&(bound>=0||weight==w)){weight=w;return;}
        weight=w;target=bound;
        for(auto& b:heap)b.f=grouped_priority(b.g,b.h,w,bound);
        std::make_heap(heap.begin(),heap.end());
    }
};
}
