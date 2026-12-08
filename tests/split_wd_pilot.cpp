#include "split_wd.hpp"
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <unordered_map>
using namespace splitwd;
std::string key(const B& b){std::string s;for(int x:b)s+=char(x);return s;}
B sample(std::mt19937& rng){auto b=goal();std::shuffle(b.begin(),b.end(),rng);int inv=0;for(int i=0;i<25;++i)for(int j=i+1;j<25;++j)if(b[i]!=24&&b[j]!=24&&b[i]>b[j])++inv;if(inv&1)std::swap(*std::find(b.begin(),b.end(),0),*std::find(b.begin(),b.end(),1));return b;}
int main(int argc,char**argv){auto start=Clock::now();std::vector<std::vector<uint32_t>> groups{{range(0,12),range(12,24)},{range(0,8),range(8,16),range(16,24)}};std::vector<WD> tables;for(size_t i=0;i<groups.size();++i)for(auto m:groups[i])for(bool h:{false,true}){tables.emplace_back(m,h);const auto& t=tables.back();std::cerr<<"mode="<<i<<" mask="<<m<<" axis="<<h<<" slots="<<t.dist.size()<<" reached="<<t.reached<<" diameter="<<t.diameter<<" seconds="<<t.seconds<<'\n';}
 auto eval=[&](const B& b){std::array<int,4> a{};size_t j=0;for(size_t i=0;i<groups.size();++i)for(size_t g=0;g<groups[i].size();++g)for(int h=0;h<2;++h)a[2*i+h]+=tables[j++].eval(b);for(int i=0;i<4;++i)if(a[i]<md(b,i%2)||(a[i]-md(b,i%2))%2)throw std::logic_error("MD/parity");return a;};
 std::cout<<"cohort,n,md_mean,lc_mean,split12_mean,split8_mean,split12_gt_md,split8_gt_md,split12_gt_lc,split8_gt_lc,violations\n";
 auto audit=[&](const char* name,const std::vector<std::pair<B,int>>& cases){uint64_t sm=0,sl=0,sa=0,sb=0,ga=0,gb=0,la=0,lb=0,bad=0;for(auto& [b,d]:cases){auto x=eval(b);int m=md(b,0)+md(b,1),l=lc(b),a=x[0]+x[1],c=x[2]+x[3];sm+=m;sl+=l;sa+=a;sb+=c;ga+=a>m;gb+=c>m;la+=a>l;lb+=c>l;bad+=d>=0&&(a>d||c>d);}double n=cases.size();std::cout<<name<<','<<cases.size()<<','<<sm/n<<','<<sl/n<<','<<sa/n<<','<<sb/n<<','<<ga<<','<<gb<<','<<la<<','<<lb<<','<<bad<<'\n';if(bad)throw std::logic_error("inadmissible");};
 std::vector<std::pair<B,int>> bfs{{goal(),0}};std::unordered_map<std::string,int> seen{{key(goal()),0}};uint64_t edges=0;for(size_t i=0;i<bfs.size();++i){auto [b,d]=bfs[i];auto a=eval(b);int z=std::find(b.begin(),b.end(),24)-b.begin();for(int p:{z-1,z+1,z-5,z+5})if(p>=0&&p<25&&std::abs(p/5-z/5)+std::abs(p%5-z%5)==1){auto c=b;std::swap(c[z],c[p]);auto v=eval(c);for(int j=0;j<4;++j)if(std::abs(a[j]-v[j])>1||((j%2)==(p/5!=z/5)&&a[j]!=v[j]))throw std::logic_error("inconsistent axis");++edges;if(d<12&&seen.emplace(key(c),d+1).second)bfs.emplace_back(c,d+1);}}
 if(bfs.size()!=42272)throw std::logic_error("BFS coverage");
 audit("exact12",bfs);std::mt19937 rng(241208);std::vector<std::pair<B,int>> u;for(int i=0;i<10000;++i)u.emplace_back(sample(rng),-1);audit("uniform10000",u);
 if(argc==2){std::ifstream in(argv[1]);std::string line;std::vector<std::pair<B,int>> cases;while(std::getline(in,line)){if(line.empty()||line[0]=='#')continue;std::istringstream row(line);int id,d;B b{};if(!(row>>id>>d))throw std::logic_error("corpus parse");for(auto& t:b)if(!(row>>t))throw std::logic_error("corpus parse");cases.emplace_back(b,d);}if(cases.empty())throw std::logic_error("empty corpus");audit("korf",cases);}
 std::cerr<<"PASS edges="<<edges<<" wall="<<std::chrono::duration<double>(Clock::now()-start).count()<<'\n';}
