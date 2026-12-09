#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>
namespace p24 {
struct IncumbentCheckpoints {
    static constexpr std::array<double,8> times{0.1,0.5,1.,2.,5.,10.,20.,30.};
    std::array<int,times.size()> lengths{-1,-1,-1,-1,-1,-1,-1,-1};
    void observe(int length,double seconds){
        if(length<0||!std::isfinite(seconds)||seconds<0)throw std::invalid_argument("invalid checkpoint observation");
        for(std::size_t i=0;i<times.size();++i)
            if(seconds<=times[i]&&(lengths[i]<0||length<lengths[i]))lengths[i]=length;
    }
};
}
