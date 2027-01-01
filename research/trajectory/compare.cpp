// Each batch starts with trial count, width, comma-separated table names.
// Boards contain only the 25 tile labels. Width 0 uses schedules 0 and 2, -1 uses all ten.
#define RELATIVE_BEAM_LIBRARY
#define RELATIVE_SHARED
#include "../relative_beam.cpp"
#include "../neighbors/edge.hpp"
#include <omp.h>
#include <iomanip>

int main(int argc,char** argv){
    if(argc!=2)return 2;
    Pdb p("6666","db",true,true,false,0,true);
    Atlas atlas(p);
    EdgeRank hard, easy("research/neighbors/easy.txt");
    std::cerr<<"ready"<<std::endl;
    std::string line;
    while(std::getline(std::cin,line)){
        std::istringstream head(line);
        int count,width;
        std::string names,rest;
        if(!(head>>count>>width>>names)||head>>rest||count<1||width< -1||width>32768)return 2;
        std::istringstream tags(names);
        std::vector<FastEdge> tables;
        std::vector<std::string> labels;
        for(std::string tag;std::getline(tags,tag,',');){
            if(tag=="base"||tag=="hard3")
                tables.emplace_back(mix_edge(hard,easy,tag=="base"?1:3));
            else{
                if(tag!="pair"&&tag!="trace"&&tag!="strong")return 2;
                tables.emplace_back(EdgeRank((std::string(argv[1])+"/"+tag+".txt").c_str()));
            }
            labels.push_back(tag);
        }
        if(tables.empty())return 2;
        std::vector<Board> inputs(count);
        for(auto& b:inputs){
            if(!std::getline(std::cin,line))return 2;
            std::istringstream in(line);
            for(auto& t:b){int x;if(!(in>>x)||x<0||x>=N)return 2;t=x;}
            if(in>>rest||!solvable(b)||b==goal())return 2;
        }
        std::cout<<"row,model,schedule,width,expanded,seconds,path"<<std::endl;
        #pragma omp parallel for schedule(dynamic)
        for(int i=0;i<count;++i){
            for(size_t j=0;j<tables.size();++j){
                auto id=(j+i)%tables.size();
                constexpr int first[]={181,0,0,0,0,-5,5,0,0,12};
                constexpr int period[]={0,0,24,16,32,0,0,4,8,24};
                for(int s=0;s<10;++s){
                    if(width>0&&s!=0)continue;
                    if(width==0&&s!=0&&s!=2)continue;
                    int w=width>0?width:8192;
                    auto start=Clock::now();
                    auto a=run<true>(atlas,inputs[i],w,first[s],period[s],181,
                                     Clock::time_point::max(),&tables[id]);
                    double seconds=std::chrono::duration<double>(Clock::now()-start).count();
                    if(!replay(inputs[i],a.moves))std::abort();
                    #pragma omp critical
                    std::cout<<i<<','<<labels[id]<<','<<s<<','<<w<<','<<a.expanded
                             <<','<<std::setprecision(8)<<seconds<<','<<a.moves<<std::endl;
                }
            }
        }
        std::cerr<<"done "<<count<<' '<<names<<std::endl;
    }
}
