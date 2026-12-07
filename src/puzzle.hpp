#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <vector>
namespace p24 {
constexpr int N=25, BLANK=24;
using Board=std::array<uint8_t,N>;
using U64=uint64_t;
struct Key { U64 lo=0,hi=0; bool operator==(const Key&)const=default; };
struct Hash { size_t operator()(Key k)const {auto mix=[](U64 x){x^=x>>30;x*=0xbf58476d1ce4e5b9ULL;x^=x>>27;x*=0x94d049bb133111ebULL;return x^(x>>31);};return mix(k.lo)^std::rotl(mix(k.hi),23);} };
inline Key pack(const Board& b){Key k;for(int i=0;i<12;i++)k.lo|=U64(b[i])<<(5*i);for(int i=12;i<24;i++)k.hi|=U64(b[i])<<(5*(i-12));k.lo|=U64(b[24]&15)<<60;k.hi|=U64(b[24]>>4)<<60;return k;}
// XOR the two 5-bit fields without repacking the full board.
inline Key moved_key(Key k,int blank_pos,int tile_pos,int tile){
    const U64 delta=U64(BLANK^tile);
    auto flip=[&](int p){
        if(p<12)k.lo^=delta<<(5*p);
        else if(p<24)k.hi^=delta<<(5*(p-12));
        else{k.lo^=(delta&15)<<60;k.hi^=(delta>>4)<<60;}
    };
    flip(blank_pos);flip(tile_pos);return k;
}
inline Board unpack(Key k){Board b{};for(int i=0;i<12;i++)b[i]=(k.lo>>(5*i))&31;for(int i=12;i<24;i++)b[i]=(k.hi>>(5*(i-12)))&31;b[24]=(k.lo>>60)|((k.hi>>60)<<4);return b;}
inline Board goal(){Board b{};for(int i=0;i<N;i++)b[i]=i;return b;}
inline int md(int a,int b){return std::abs(a/5-b/5)+std::abs(a%5-b%5);}
inline int transpose(int p){return p%5*5+p/5;}
inline bool valid(const Board& b){uint32_t m=0;for(int t:b){if(t>=N||(m&(1u<<t)))return false;m|=1u<<t;}return true;}
inline bool solvable(const Board& b){if(!valid(b))return false;int inv=0;for(int i=0;i<N;i++)for(int j=i+1;j<N;j++)if(b[i]!=BLANK&&b[j]!=BLANK&&b[i]>b[j])inv++;return inv%2==0;}
inline int blank(const Board& b){return int(std::find(b.begin(),b.end(),BLANK)-b.begin());}
constexpr int D[4]={-1,1,-5,5};constexpr char LABEL[4]={'L','R','U','D'};
inline int neighbor(int p,int m){int q=p+D[m];return q>=0&&q<N&&(m>=2||q/5==p/5)?q:-1;}
inline bool replay(Board b,const std::string& s){int z=blank(b);for(char c:s){auto m=std::find(LABEL,LABEL+4,c)-LABEL;if(m==4)return false;int q=neighbor(z,m);if(q<0)return false;std::swap(b[z],b[q]);z=q;}return b==goal();}
inline int manhattan(const Board& b){int h=0;for(int p=0;p<N;p++)if(b[p]!=BLANK)h+=md(p,b[p]);return h;}
// Minimum removals to make each goal row/column increasing.
inline int line_conflict(const Board& b){int h=manhattan(b);for(int axis=0;axis<2;axis++)for(int line=0;line<5;line++){int a[5],n=0;for(int j=0;j<5;j++){int p=axis?j*5+line:line*5+j;int t=b[p];if(t==BLANK)continue;if((axis?t%5:t/5)==line)a[n++]=axis?t/5:t%5;}int lis[5],len=0;for(int i=0;i<n;i++){auto it=std::lower_bound(lis,lis+len,a[i]);if(it==lis+len)len++;*it=a[i];}h+=2*(n-len);}return h;}
inline U64 entries(int k){U64 n=1;for(int i=0;i<k;i++)n*=N-i;return n;}
inline uint32_t rank(U64 packed,int k){uint32_t used=0,r=0;for(int i=0;i<k;i++){unsigned p=(packed>>(5*(k-1-i)))&31;r=r*(N-i)+p-std::popcount(used&((1u<<p)-1));used|=1u<<p;}return r;}
inline std::vector<std::vector<int>> partition(const std::string& p){
 if(p=="444444")return {{0,1,5,6},{2,3,7,8},{4,9,14,19},{10,11,15,16},{12,13,17,18},{20,21,22,23}};
 if(p=="55554")return {{0,1,2,5,6},{3,4,8,9,14},{7,10,11,12,15},{13,17,18,19,23},{16,20,21,22}};
 if(p=="6666")return {{0,1,2,5,6,7},{3,4,8,9,13,14},{10,11,15,16,20,21},{12,17,18,19,22,23}};
 if(p=="7656")return {{0,1,2,5,6,7,10},{3,4,8,9,13,14},{11,15,16,20,21},{12,17,18,19,22,23}};
 if(p=="7665")return {{0,1,2,5,6,7,10},{3,4,8,9,13,14},{11,15,16,20,21,22},{12,17,18,19,23}};
 if(p=="6666b")return {{0,1,5,6,10,11},{2,3,4,7,8,9},{12,13,14,17,18,19},{15,16,20,21,22,23}};
 throw std::invalid_argument("partition must be 444444, 55554, 6666, 6666b, 7656 or 7665");}
inline std::string group_name(const std::vector<int>& g){std::string s;for(int t:g){if(!s.empty())s+='_';s+=std::to_string(t);}return s;}
}
