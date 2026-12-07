#pragma once
#include <cstdint>
#include <stdexcept>
#include <vector>
namespace p24 {
class PackedVisited {
    uint64_t count; unsigned width,mask;
    std::vector<uint8_t> data;
public:
    PackedVisited(uint64_t n,unsigned w):count(n),width(w),mask(0){
        if(w<1||w>8||n>(UINT64_MAX-7)/w)throw std::invalid_argument("packed visited dimensions");
        mask=(1u<<w)-1;data.resize((n*w+7)/8+1);
    }
    uint8_t get(uint64_t r)const{
        if(r>=count)throw std::out_of_range("visited rank");
        uint64_t bit=r*width,off=bit/8;
        return uint8_t(((unsigned(data[off])|(unsigned(data[off+1])<<8))>>(bit%8))&mask);
    }
    void mark(uint64_t r,unsigned flag){
        if(r>=count||!flag||(flag&~mask))throw std::out_of_range("visited flag");
        uint64_t bit=r*width,off=bit/8;unsigned word=flag<<(bit%8);
        data[off]|=uint8_t(word);data[off+1]|=uint8_t(word>>8);
    }
    size_t bytes()const{return data.size();}
};
}
