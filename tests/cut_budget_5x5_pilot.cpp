#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cstdint>
#include <deque>
#include <fstream>
#include <iostream>
#include <numeric>
#include <random>
#include <stdexcept>
#include <unordered_map>
#include <vector>
using B=std::array<int,25>;using A=std::array<int,256>;using G=std::array<int,3>;using Clock=std::chrono::steady_clock;
constexpr int P=390625;
B goal(){B b{};std::iota(b.begin(),b.end(),0);return b;}
int md(int a,int b){return std::abs(a/5-b/5)+std::abs(a%5-b%5);}
int cut(int a,int b){return a/5==b/5?std::min(a%5,b%5):4+std::min(a/5,b/5);}
struct Edge{int to=-1;uint8_t bit=0;};using Graph=std::vector<std::array<Edge,4>>;
int enc(int a,int b,int c,int z){return ((a*25+b)*25+c)*25+z;}
Graph graph(){Graph e(P);for(int a=0;a<25;++a)for(int b=0;b<25;++b)if(b!=a)for(int c=0;c<25;++c)if(c!=a&&c!=b)for(int z=0;z<25;++z)if(z!=a&&z!=b&&z!=c){int j=0;for(int p:{z-1,z+1,z-5,z+5})if(p>=0&&p<25&&md(z,p)==1)e[enc(a,b,c,z)][j++]={enc(p==a?z:a,p==b?z:b,p==c?z:c,p),uint8_t((p==a||p==b||p==c)?1u<<cut(z,p):0)};}return e;}
std::vector<int> masks(){std::vector<int> v;for(int i=0;i<8;++i)v.push_back(1<<i);for(int i=0;i<7;++i)if(i!=3)v.push_back(3<<i);for(int i=0;i<4;++i)for(int j=4;j<8;++j)v.push_back((1<<i)|(1<<j));v.insert(v.end(),{15,240,255});return v;}
struct Tables{G tiles;std::vector<std::vector<uint8_t>> d;Tables(G g,const Graph& edges,const std::vector<int>& masks):tiles(g){for(int m:masks){std::vector<uint8_t> a(P,255);std::deque<int> q;int root=enc(g[0],g[1],g[2],24);a[root]=0;q.push_back(root);while(!q.empty()){int s=q.front();q.pop_front();for(auto e:edges[s])if(e.to>=0){int cost=bool(e.bit&m),v=a[s]+cost;if(v<a[e.to]){a[e.to]=v;if(cost)q.push_back(e.to);else q.push_front(e.to);}}}if(std::count_if(a.begin(),a.end(),[](int x){return x<255;})!=303600)throw std::logic_error("abstract coverage");d.push_back(std::move(a));}}};
std::array<int,2> conflicts(const B& b){std::array<int,2> c{};for(int axis=0;axis<2;++axis)for(int line=0;line<5;++line){int lis[5],n=0,k=0;for(int j=0;j<5;++j){int t=b[axis?j*5+line:line*5+j];if(t==24||(axis?t%5:t/5)!=line)continue;int x=axis?t/5:t%5;auto p=std::lower_bound(lis,lis+k,x);if(p==lis+k)++k;*p=x;++n;}c[axis?0:1]+=n-k;}return c;}
A constraints(const B& b,const std::vector<Tables>& t,const std::vector<int>& masks){B pos{};for(int i=0;i<25;++i)pos[b[i]]=i;A m{},r{};for(int tile=0;tile<24;++tile){int p=pos[tile];for(int i=0;i<4;++i){m[1<<i]+=((p%5<=i)!=(tile%5<=i));m[16<<i]+=((p/5<=i)!=(tile/5<=i));}}for(int s=1;s<256;++s)if(std::popcount(unsigned(s))>1){int bit=s&-s;m[s]=m[s^bit]+m[bit];}for(auto& a:t){auto g=a.tiles;int key=enc(pos[g[0]],pos[g[1]],pos[g[2]],pos[24]);for(size_t i=0;i<masks.size();++i)r[masks[i]]+=a.d[i][key];}for(int s:masks){if(r[s]<m[s]||((r[s]-m[s])&1))throw std::logic_error("parity");r[s]=(r[s]-m[s])/2;}auto c=conflicts(b);r[15]=std::max(r[15],c[0]);r[240]=std::max(r[240],c[1]);r[0]=m[255];return r;}
int disjoint(const A& r,const std::vector<int>& masks){A dp{};for(int m:masks)if(r[m])for(int s=255;s>=0;--s)if(!(s&m))dp[s|m]=std::max(dp[s|m],dp[s]+r[m]);return *std::max_element(dp.begin(),dp.end());}
// A cutoff returns only a certified lower bound, never a feasible upper bound.
int closure(const A& r,const std::vector<int>& masks,int lower,bool& complete){std::array<int,8>x{};int start=0,nodes=0;for(int i=0;i<8;++i){x[i]=r[1<<i];start+=x[i];}lower=std::max(lower,start);complete=false;for(int budget=lower;;++budget){auto dfs=[&](auto&& self,int used)->int{if(++nodes>2000)return -1;int selected=0,best=0;for(int m:masks){int sum=0;for(unsigned a=m;a;a&=a-1)sum+=x[std::countr_zero(a)];int deficit=r[m]-sum;if(deficit>budget-used)return 0;if(deficit>best){best=deficit;selected=m;}}if(!selected)return 1;for(unsigned a=selected;a;a&=a-1){int i=std::countr_zero(a);++x[i];int ans=self(self,used+1);--x[i];if(ans!=0)return ans;}return 0;};int ans=dfs(dfs,start);if(ans<0)return budget;if(ans>0){complete=true;return budget;}}}
std::string key(const B& b){std::string s;for(int x:b)s+=char(x);return s;}
B sample(std::mt19937& rng){B b=goal();std::shuffle(b.begin(),b.end(),rng);int inv=0;for(int i=0;i<25;++i)for(int k=i+1;k<25;++k)if(b[i]!=24&&b[k]!=24&&b[i]>b[k])++inv;if(inv&1)std::swap(*std::find(b.begin(),b.end(),0),*std::find(b.begin(),b.end(),1));return b;}
int main(int argc,char**argv){auto begin=Clock::now();auto m=masks();auto edges=graph();std::vector<Tables> t;for(G g:{G{0,1,2},G{5,6,7},G{3,4,8},G{9,13,14},G{10,11,15},G{16,20,21},G{12,17,18},G{19,22,23}})t.emplace_back(g,edges,m);std::cerr<<"tables="<<t.size()*m.size()<<" bytes="<<t.size()*m.size()*P<<" generation_s="<<std::chrono::duration<double>(Clock::now()-begin).count()<<'\n';
std::mt19937 rng(2409);std::vector<A> train;for(int j=0;j<300;++j)train.push_back(constraints(sample(rng),t,m));std::vector<int> selected={15,240,255};for(int i=0;i<8;++i)selected.push_back(1<<i);for(int k=0;k<6;++k){int best=-1;long gain=0;std::vector<int> old;for(auto& r:train)old.push_back(disjoint(r,selected));for(int candidate:m)if(std::find(selected.begin(),selected.end(),candidate)==selected.end()){auto trial=selected;trial.push_back(candidate);long g=0;for(size_t j=0;j<train.size();++j)g+=disjoint(train[j],trial)-old[j];if(g>gain){gain=g;best=candidate;}}if(best<0)break;selected.push_back(best);std::cerr<<"selected="<<best<<" train_gain="<<gain<<'\n';}
std::cout<<"cohort,n,base_mean,axis_mean,cover_mean,integer_mean,selected_mean,axis_gain_cases,cover_gain_cases,integer_gain_cases,selected_gain_cases,integer_cutoffs,violations,seconds\n";
auto test=[&](const char* name,const std::vector<std::pair<B,int>>& boards){auto start=Clock::now();std::array<uint64_t,5> sums{},gains{};int bad=0,cutoffs=0;for(auto& [b,d]:boards){auto r=constraints(b,t,m);auto lc=conflicts(b);int base=std::max(r[255],lc[0]+lc[1]),axis=std::max(r[255],r[15]+r[240]),cover=disjoint(r,m);bool ok=false;int x=closure(r,m,cover,ok),sh=disjoint(r,selected);std::array<int,5> h{base,axis,cover,x,sh};for(int i=0;i<5;++i){h[i]=r[0]+2*h[i];sums[i]+=h[i];gains[i]+=h[i]>h[0];if(d>=0&&h[i]>d)++bad;if(h[i]<h[0])throw std::logic_error("dominance");}if(x<cover||sh>cover)throw std::logic_error("closure dominance");cutoffs+=!ok;}std::cout<<name<<','<<boards.size();for(auto s:sums)std::cout<<','<<double(s)/boards.size();for(int i=1;i<5;++i)std::cout<<','<<gains[i];std::cout<<','<<cutoffs<<','<<bad<<','<<std::chrono::duration<double>(Clock::now()-start).count()<<'\n';if(bad)throw std::logic_error("bound violation");};
std::vector<std::pair<B,int>> bfs{{goal(),0}};std::unordered_map<std::string,int> seen{{key(goal()),0}};for(size_t i=0;i<bfs.size();++i){auto [b,d]=bfs[i];if(d==12)continue;int z=std::find(b.begin(),b.end(),24)-b.begin();for(int p:{z-1,z+1,z-5,z+5})if(p>=0&&p<25&&md(p,z)==1){B c=b;std::swap(c[p],c[z]);if(seen.emplace(key(c),d+1).second)bfs.emplace_back(c,d+1);}}if(bfs.size()!=42272)throw std::logic_error("concrete coverage");test("exact12",bfs);
std::vector<std::pair<B,int>> uniform;for(int j=0;j<1000;++j)uniform.emplace_back(sample(rng),-1);test("uniform1000",uniform);
if(argc==2){std::ifstream in(argv[1]);std::vector<std::pair<B,int>> corpus;B b;int d;while(in>>d){for(int& x:b)if(!(in>>x))throw std::logic_error("bad corpus");corpus.emplace_back(b,d);}if(corpus.size()!=50)throw std::logic_error("corpus count");test("korf50",corpus);}}
