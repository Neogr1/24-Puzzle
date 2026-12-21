#define RELATIVE_BEAM_LIBRARY
#include "relative_beam.cpp"
#include <sys/resource.h>
#include <omp.h>
#include <iomanip>
struct Job {std::string name;int upper,first,period;Board b;};
int main(int argc,char**argv){
    if(argc<3)return 2;
    int width=std::stoi(argv[1]);
    if(width<1||width>65536)return 2;
    std::vector<Job> jobs;
    Job j;
    while(std::cin>>j.name>>j.upper){
        for(auto& t:j.b){int x;if(!(std::cin>>x)||x<0||x>=N)return 2;t=x;}
        if(!solvable(j.b)||j.upper<1||j.upper>181)return 2;
        for(int i=2;i<argc;i++){
            std::string cmd=argv[i];
            auto p=cmd.find('/');
            j.first=std::stoi(cmd);j.period=p==cmd.npos?0:std::stoi(cmd.substr(p+1));
            if(j.first < -180||j.period<0||(j.first<0&&j.period!=0))return 2;
            jobs.push_back(j);
        }
    }
    auto start=Clock::now();
    const Atlas atlas;
    std::cerr<<"load "<<std::chrono::duration<double>(Clock::now()-start).count()<<"s, jobs "<<jobs.size()<<"\n";
    #pragma omp parallel for schedule(dynamic,1)
    for(size_t i=0;i<jobs.size();i++){
        auto& job=jobs[i];
        auto t=Clock::now();
        auto a=run(atlas,job.b,width,job.first,job.period,job.upper);
        double sec=std::chrono::duration<double>(Clock::now()-t).count();
        #pragma omp critical
        std::cout<<job.name<<','<<width<<','<<job.first<<','<<job.period<<','<<job.upper<<','<<a.expanded<<','<<std::setprecision(8)<<sec<<','<<a.moves<<std::endl;
    }
    struct rusage u{};getrusage(RUSAGE_SELF,&u);
    std::cerr<<"rss_kib "<<u.ru_maxrss<<" wall "<<std::chrono::duration<double>(Clock::now()-start).count()<<"\n";
}
