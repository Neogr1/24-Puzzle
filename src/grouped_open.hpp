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
    size_t count=0, selected=0;
    // Remove an arbitrary heap entry, preserving the ordinary root order.
    void erase_bucket(size_t i){
        if(i==0){std::pop_heap(heap.begin(),heap.end());heap.pop_back();return;}
        if(i+1==heap.size()){heap.pop_back();return;}
        heap[i]=heap.back();heap.pop_back();
        if(heap[(i-1)/2]<heap[i]){
            while(i&&heap[(i-1)/2]<heap[i]){size_t p=(i-1)/2;std::swap(heap[p],heap[i]);i=p;}
        }else{
            while(2*i+1<heap.size()){
                size_t c=2*i+1;if(c+1<heap.size()&&heap[c]<heap[c+1])++c;
                if(!(heap[i]<heap[c]))break;
                std::swap(heap[i],heap[c]);i=c;
            }
        }
    }
    static uint64_t key(uint32_t g,uint16_t h){return (uint64_t(g)<<16)|h;}
public:
    bool empty()const{return heap.empty();}
    size_t size()const{return count;}
    size_t buckets()const{return heap.size();}
    void push(uint32_t id,uint32_t g,uint16_t h){
        selected=0;
        auto [it,created]=ids.try_emplace(key(g,h));
        it->second.push_back(id);++count;
        if(created){
            heap.push_back({grouped_priority(g,h,weight,target),g,h});
            std::push_heap(heap.begin(),heap.end());
        }
    }
    template<class Score> bool prefer(size_t n,Score score){
        selected=0;
        if(heap.empty())return false;
        const auto& b=heap.front();return sampled_tie(ids.at(key(b.g,b.h)),n,score);
    }
    // Score one LIFO candidate per bucket in a bounded prefix of the heap.
    // This is a heap-prefix sample, not the exact k best buckets. Selection
    // applies to the next pop only; it never changes g/h or proof buckets.
    template<class Score> bool prefer_across(size_t n,Score score){
        selected=0;
        if(heap.empty()||n<2)return false;
        double best=score(ids.at(key(heap[0].g,heap[0].h)).back(),heap[0].f);
        for(size_t i=1;i<std::min(n,heap.size());++i){
            const auto& b=heap[i];double v=score(ids.at(key(b.g,b.h)).back(),b.f);
            if(v<best){best=v;selected=i;}
        }
        return selected!=0;
    }
    uint32_t top()const{
        const auto& b=heap[selected];
        return ids.at(key(b.g,b.h)).back();
    }
    void pop(){
        const size_t i=selected;selected=0;
        const auto& b=heap[i];
        auto it=ids.find(key(b.g,b.h));
        it->second.pop_back();--count;
        if(it->second.empty()){
            ids.erase(it);
            erase_bucket(i);
        }
    }
    void reweight(double w,int bound=-1){
        selected=0;
        if(target==bound&&(bound>=0||weight==w)){weight=w;return;}
        weight=w;target=bound;
        for(auto& b:heap)b.f=grouped_priority(b.g,b.h,w,bound);
        std::make_heap(heap.begin(),heap.end());
    }
};
}
