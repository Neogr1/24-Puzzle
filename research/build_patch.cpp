#include "compact_generate.hpp"
using namespace p24;
// map the target blank to position 24 by a board symmetry if possible.
// Otherwise remove its representative from the seven uncovered squares.
int main(int argc,char**argv){
    if(argc!=2) return 2;
    int z=std::stoi(argv[1]);
    std::vector<int> g{12,17,18,19,22,23,24};
    if(std::erase(g,z)!=1) return 2;
    ZeroAware extra;
    auto d=generate_compact(g,&extra,{},false,nullptr,z);
    auto file="db/patch"+std::to_string(z)+".bin";
    std::ofstream out(file,std::ios::binary);
    out.write((char*)d.data(),d.size());out.close();
    if(!out)throw std::runtime_error("write failed");
    extra.write(file+".zero.gz",d.size(),g);
}
