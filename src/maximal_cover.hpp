#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>
#include <functional>
#include <stdexcept>
namespace p24 {
class MaximalResidualCover {
    static constexpr unsigned NONE=56;
    std::vector<std::array<unsigned,4>> rows;
public:
    explicit MaximalResidualCover(const std::vector<uint32_t>& masks){
        if(masks.size()>56)throw std::invalid_argument("too many masks");
        std::array<unsigned,4> row;row.fill(NONE);
        std::function<void(unsigned,unsigned,uint32_t)> rec=[&](unsigned start,unsigned depth,uint32_t used){
            if(std::all_of(masks.begin(),masks.end(),[&](uint32_t m){return (m&used)!=0;})){rows.push_back(row);return;}
            if(depth==4)throw std::logic_error("nonmaximal full cover");
            for(unsigned i=start;i<masks.size();++i)if(!(masks[i]&used)){row[depth]=i;rec(i+1,depth+1,used|masks[i]);row[depth]=NONE;}
        };
        rec(0,0,0);
    }
    size_t size()const{return rows.size();}
    int max_residual(const std::array<int,57>& v)const{
        int best=0;for(const auto& c:rows)best=std::max(best,v[c[0]]+v[c[1]]+v[c[2]]+v[c[3]]);return best;
    }
    bool reaches(const std::array<int,57>& v,int threshold)const{
        for(const auto& c:rows)if(v[c[0]]+v[c[1]]+v[c[2]]+v[c[3]]>=threshold)return true;
        return false;
    }
};
}
