#include <array>
#include <cstdint>
#include <iostream>
#include <vector>
#include <chrono>
#include <cstdlib>
#include <algorithm>
#include <string>
struct Record { std::array<uint64_t,4> data; };
static_assert(sizeof(Record)==32);
int main(int argc,char**argv){if(argc!=3)return 2;size_t n=std::stoull(argv[1]);bool reserve=std::stoi(argv[2]);std::vector<Record> a;auto t=std::chrono::steady_clock::now();a.reserve(reserve?n:std::min<size_t>(n,1000000));size_t changes=0;for(size_t i=0;i<n;++i){auto old=a.capacity();a.push_back({{i,i^0xabcdefu,i*3,i+7}});changes+=a.capacity()!=old;}uint64_t sum=0;for(auto& r:a)sum+=r.data[0]+r.data[2];if(sum!=2*n*(n-1))return 3;std::cout<<n<<','<<reserve<<','<<a.capacity()<<','<<changes<<','<<sum<<','<<std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count()<<'\n';}
