#include "compact_generate.hpp"
using namespace p24;
int main(int argc,char**argv){
 int i=std::stoi(argv[1]),z=i<4?24:i;
 auto g=partition("6666")[i<4?i:3];
 if(i>=4){g.push_back(24);std::erase(g,z);}
 ZeroAware extra;
 progress_enabled=true;
 auto d=generate_compact(g,&extra,{},false,nullptr,z);
 std::string file=i<4?"db/6666/"+group_name(g)+".bin":"db/patch"+std::to_string(z)+".bin";
 write_pdb(file,d);extra.write(file+".zero.gz",d.size(),g);
}
