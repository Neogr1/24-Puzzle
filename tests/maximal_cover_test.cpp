#include "maximal_cover.hpp"
#include <random>
#include <chrono>
#include <iostream>
using namespace p24;
int main(){
 std::vector<uint32_t> masks{231,25368,3247104,13504512,3171,7569408,924,9203712,15597568,1149984,4295,13393920,3376128,6243,13516800,8988,4323,9200128,414,7265,4508,13080,3379200,1154048};
 std::vector<std::array<unsigned,4>> rows;std::array<unsigned,4> row;row.fill(56);
 std::function<void(unsigned,unsigned,uint32_t)> rec=[&](unsigned start,unsigned depth,uint32_t used){rows.push_back(row);if(depth==4)return;for(unsigned i=start;i<masks.size();++i)if(!(masks[i]&used)){row[depth]=i;rec(i+1,depth+1,used|masks[i]);row[depth]=56;}};rec(0,0,0);
 MaximalResidualCover fast(masks);if(rows.size()!=351||fast.size()!=148)throw std::logic_error("geometry");
 std::mt19937 rng(241211);std::vector<std::array<int,57>> v(100000);std::vector<int> truth;truth.reserve(v.size());
 for(auto& a:v)for(unsigned i=0;i<24;++i)a[i]=rng()%3?0:2*(rng()%12);
 auto start=std::chrono::steady_clock::now();for(auto& a:v){int best=0;for(auto& c:rows)best=std::max(best,a[c[0]]+a[c[1]]+a[c[2]]+a[c[3]]);truth.push_back(best);}auto mid=std::chrono::steady_clock::now();long long sum=0;
 for(auto& a:v){sum+=fast.max_residual(a);}auto end=std::chrono::steady_clock::now();
 for(size_t i=0;i<v.size();++i){if(fast.max_residual(v[i])!=truth[i])throw std::logic_error("max mismatch");for(int t:{0,2,8,16,32,64,96})if(fast.reaches(v[i],t)!=(truth[i]>=t))throw std::logic_error("threshold mismatch");}
 std::cout<<"PASS "<<v.size()<<" max checks, "<<v.size()*7<<" threshold checks; covers "<<rows.size()<<" -> "<<fast.size()<<"; old "<<std::chrono::duration<double>(mid-start).count()<<"s fast "<<std::chrono::duration<double>(end-mid).count()<<"s checksum "<<sum<<'\n';
}
