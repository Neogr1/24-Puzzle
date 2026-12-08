#pragma once
#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <unordered_map>
#include <vector>
#include "sampled_tie.hpp"
#include "grouped_priority.hpp"
namespace p24 {
class GroupedOpenPilot {
    struct Bucket {
        double f; uint32_t g; uint16_t h; std::vector<uint32_t>* records;
        bool operator<(const Bucket& b)const{return f!=b.f?f>b.f:h!=b.h?h>b.h:g>b.g;}
    };
    std::unordered_map<uint64_t,std::vector<uint32_t>> ids;
    std::vector<Bucket> heap;
    double weight=1; int target=-1; size_t count=0; bool cached=false;
    static uint64_t key(uint32_t g,uint16_t h){return (uint64_t(g)<<16)|h;}
public:
    GroupedOpenPilot()=default;
    GroupedOpenPilot(const GroupedOpenPilot&)=delete;
    GroupedOpenPilot& operator=(const GroupedOpenPilot&)=delete;
    GroupedOpenPilot(GroupedOpenPilot&&)=default;
    GroupedOpenPilot& operator=(GroupedOpenPilot&&)=default;
    void set_cached(bool on){if(!empty())throw std::logic_error("OPEN not empty");cached=on;}
    void clear(){std::vector<Bucket>{}.swap(heap);decltype(ids){}.swap(ids);count=0;weight=1;target=-1;}
    bool empty()const{return heap.empty();}
    size_t size()const{return count;}
    size_t buckets()const{return heap.size();}
    void push(uint32_t id,uint32_t g,uint16_t h){
        auto [it,created]=ids.try_emplace(key(g,h));it->second.push_back(id);++count;
        if(created){heap.push_back({grouped_priority(g,h,weight,target),g,h,&it->second});std::push_heap(heap.begin(),heap.end());}
    }
    template<class Score> bool prefer(size_t n,Score score){if(heap.empty())return false;const auto& b=heap.front();return sampled_tie(cached?*b.records:ids.at(key(b.g,b.h)),n,score);}
    uint32_t top()const{const auto& b=heap.front();return (cached?*b.records:ids.at(key(b.g,b.h))).back();}
    void pop(){const auto& b=heap.front();auto& v=cached?*b.records:ids.at(key(b.g,b.h));v.pop_back();--count;if(v.empty()){auto k=key(b.g,b.h);std::pop_heap(heap.begin(),heap.end());heap.pop_back();ids.erase(k);}}
    void reweight(double w,int bound=-1){if(target==bound&&(bound>=0||weight==w)){weight=w;return;}weight=w;target=bound;for(auto& b:heap)b.f=grouped_priority(b.g,b.h,w,bound);std::make_heap(heap.begin(),heap.end());}
};
}
