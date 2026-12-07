#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>
namespace p24 {
// Reorder only a bounded suffix of a single equal-(g,h) bucket.
template<class Score> bool sampled_tie(std::vector<uint32_t>& ids,size_t n,Score score){
 if(ids.size()<2||n<2)return false;
 size_t best=ids.size()-1; double value=score(ids[best]);
 for(size_t i=1;i<std::min(n,ids.size());++i){size_t j=ids.size()-1-i;double v=score(ids[j]);if(v<value){best=j;value=v;}}
 if(best==ids.size()-1)return false;
 std::swap(ids[best],ids.back());return true;
}
}
