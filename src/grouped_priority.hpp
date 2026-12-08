#pragma once
#include <cstdint>
#include <limits>
namespace p24 {
inline double grouped_priority(uint32_t g,uint16_t h,double weight,int target){
    if(target<0)return g+weight*h;
    if(uint64_t(g)+h>uint64_t(target))return std::numeric_limits<double>::infinity();
    if(!h)return 0;
    return double(h)/double(target-int(g));
}
}
