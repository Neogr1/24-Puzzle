#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <array>
using namespace std;
struct Record{uint64_t lo,hi;uint32_t g;uint16_t h;bool open;};static_assert(sizeof(Record)==24);
constexpr uint32_t NONE=UINT32_MAX,MASK=(1u<<25)-1;
uint64_t mix(uint64_t x){x^=x>>30;x*=0xbf58476d1ce4e5b9ULL;x^=x>>27;x*=0x94d049bb133111ebULL;return x^(x>>31);}
uint64_t hash_key(const Record& r){return mix(r.lo)^mix(r.hi);}
struct Table{const vector<Record>& r;vector<uint32_t> s;vector<uint32_t> order;array<uint64_t,1024> counts{};uint64_t probes=0;
 Table(const vector<Record>& rr):r(rr),s(r.size()+r.size()/2+1,NONE){order.reserve(r.size()/2);}
 size_t slot(const Record& a,uint64_t h){size_t i=(uint64_t(uint32_t(h))*s.size())>>32;uint32_t tag=uint32_t(h>>57)<<25;while(true){++probes;auto v=s[i];if(v==NONE)return i;if((v&~MASK)==tag&&r[v&MASK].lo==a.lo&&r[v&MASK].hi==a.hi)return i;if(++i==s.size())i=0;}}
 void push(uint32_t i){order.push_back(i);++counts[r[i].g+r[i].h];}
 void rebuild(bool single){for(uint32_t i=0;i<r.size();++i){auto& a=r[i];auto h=hash_key(a);size_t p=slot(a,h);uint32_t old=s[p]==NONE?NONE:s[p]&MASK;if(old==NONE||r[old].g>a.g){if(single&&old!=NONE&&r[old].open)throw logic_error("superseded live");s[p]=i|(uint32_t(h>>57)<<25);}else if(single&&a.open)throw logic_error("nonbest live");if(single&&a.open)push(i);}if(!single)for(uint32_t i=0;i<r.size();++i)if(r[i].open){if((s[slot(r[i],hash_key(r[i]))]&MASK)!=i)throw logic_error("live mismatch");push(i);}}
 uint64_t checksum(){uint64_t c=0;for(uint32_t x:s)c=c*31+x;for(uint32_t x:order)c=c*31+x;for(auto x:counts)c=c*31+x;return c;}};
int main(){constexpr uint32_t N=6000000,K=4000000;vector<Record> r;r.reserve(N);for(uint32_t i=0;i<N;++i){uint32_t k=i%K;bool later=k<N-K&&i<K;uint64_t x=mix(k+1);r.push_back({x,mix(x),uint32_t(100+(x%80)-(i>=K?2:0)),uint16_t(x%100),!later&&x%3==0});}Table a(r),b(r);a.rebuild(false);b.rebuild(true);if(a.s!=b.s||a.order!=b.order||a.counts!=b.counts)throw logic_error("mismatch");auto check=a.checksum();cout<<"mode,rep,records,open,probes,seconds,checksum\n";for(int rep=0;rep<4;++rep)for(int j=0;j<2;++j){bool single=(rep+j)%2;Table t(r);auto start=chrono::steady_clock::now();t.rebuild(single);double sec=chrono::duration<double>(chrono::steady_clock::now()-start).count();if(t.checksum()!=check)throw logic_error("checksum");cout<<single<<','<<rep<<','<<N<<','<<t.order.size()<<','<<t.probes<<','<<sec<<','<<check<<'\n';}}
