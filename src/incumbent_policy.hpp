#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>
#include <utility>
#include "incumbent_checkpoints.hpp"
namespace p24 {
struct IncumbentTrace {
    int first_length=-1,best_length=-1;
    double first_seconds=-1,best_seconds=-1;
    uint64_t updates=0;
    IncumbentCheckpoints checkpoints;
    std::vector<std::pair<double,int>> events;
    void observe(int length,double seconds){
        if(length<0||!std::isfinite(seconds)||seconds<0||(updates&&seconds<best_seconds))throw std::invalid_argument("invalid incumbent observation");
        if(updates&&length>=best_length)return;
        if(!updates){first_length=length;first_seconds=seconds;}
        best_length=length;best_seconds=seconds;++updates;events.emplace_back(seconds,length);
        checkpoints.observe(length,seconds);
    }
};
inline double incumbent_weight(double adaptive,double fixed,bool found){
    return found&&fixed>0?fixed:adaptive;
}
inline bool valid_post_weight(double w){return std::isfinite(w)&&(w==0||(w>=1&&w<=4));}
}

