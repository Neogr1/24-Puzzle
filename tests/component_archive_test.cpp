#include "packed_visited.hpp"
#include "component_codec.hpp"
#include <iostream>
#include <random>
#include <sstream>
using namespace p24;
int main(){
    std::mt19937 rng(241207);constexpr size_t n=100003;
    uint64_t checks=0;
    for(unsigned w=1;w<=8;++w){PackedVisited p(n,w);std::vector<uint8_t> reference(n);
        for(int i=0;i<200000;++i){size_t r=rng()%n;unsigned flag=1u<<(rng()%w);p.mark(r,flag);reference[r]|=flag;if(p.get(r)!=reference[r])throw std::logic_error("mark mismatch");++checks;}
        for(size_t r=0;r<n;++r){if(p.get(r)!=reference[r])throw std::logic_error("neighbor corruption");++checks;}
        std::cout<<"visited_width="<<w<<" bytes="<<p.bytes()<<'\n';
    }
    uint64_t archive_checks=0, rejected=0;
    for(unsigned w=2;w<=4;++w){ComponentCodec c(n,w);std::vector<unsigned> values(n);
        for(size_t r=0;r<n;++r)if(rng()%4==0){values[r]=1+rng()%127;c.set(r,values[r]);}
        c.seal();
        std::ostringstream out(std::ios::binary);c.write(out,12345,67890);auto bytes=out.str();
        std::istringstream in(bytes,std::ios::binary);auto d=ComponentCodec::read(in,12345,67890,n);
        if(!c.same_encoding(d))throw std::logic_error("archive differs");
        for(size_t r=0;r<n;++r){if(d.get(r)!=values[r])throw std::logic_error("archive query differs");++archive_checks;}
        auto reject=[&](std::string bad,uint64_t signature,uint64_t fingerprint){bool ok=false;try{std::istringstream x(bad,std::ios::binary);auto a=ComponentCodec::read(x,signature,fingerprint,n);(void)a;}catch(const std::runtime_error&){ok=true;}if(!ok)throw std::logic_error("corrupt archive accepted");++rejected;};
        reject(bytes,12346,67890);reject(bytes,12345,67891);reject(bytes.substr(0,bytes.size()-1),12345,67890);reject(bytes+"x",12345,67890);
        auto corrupt=bytes;auto offset=48+(n*w+7)/8+1;corrupt.at(offset)=0;reject(corrupt,12345,67890);
        std::cout<<"archive_width="<<w<<" bytes="<<bytes.size()<<" escapes="<<d.escapes()<<'\n';
    }
    std::cout<<"PASS visited_checks="<<checks<<" archive_checks="<<archive_checks<<" corrupt_rejected="<<rejected<<'\n';
}
