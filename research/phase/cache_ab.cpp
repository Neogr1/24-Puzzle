#define RELATIVE_BEAM_LIBRARY
#define RELATIVE_SHARED
#include "../relative_beam.cpp"
#include <iomanip>
int main(int argc,char**argv){
    if(argc!=2)return 2;
    int width=std::stoi(argv[1]);if(width<1||width>65536)return 2;
    Pdb p("6666","db",true,true,false,0,true);
    Atlas atlas(p);
    int count=0;std::string id;int upper;
    std::cout<<"case,width,first,period,expanded,plain_s,cached_s,path\n";
    while(std::cin>>id>>upper){
        Board b;
        for(auto& t:b){int v;if(!(std::cin>>v)||v<0||v>=25)return 2;t=v;}
        if(!solvable(b))return 2;
        for(auto [first,period]:{std::pair(0,0),std::pair(8,0),std::pair(12,12),std::pair(-4,0)}){
            Answer result[2];double timing[2];
            for(int k=0;k<2;k++){
                int j=(k+count)%2;auto t=Clock::now();
                result[j]=j?run<true>(atlas,b,width,first,period,upper):run<false>(atlas,b,width,first,period,upper);
                timing[j]=std::chrono::duration<double>(Clock::now()-t).count();
            }
            if(result[0].expanded!=result[1].expanded||result[0].moves!=result[1].moves)throw std::logic_error("cache mismatch");
            std::cout<<id<<','<<width<<','<<first<<','<<period<<','<<result[0].expanded<<','<<std::setprecision(9)<<timing[0]<<','<<timing[1]<<','<<result[0].moves<<std::endl;
        }
        count++;
    }
}
