#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cstdint>
#include <deque>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <unordered_map>
#include <vector>
using B=std::array<int,9>; using G=std::array<int,4>; using A=std::array<int,16>;
constexpr int P=59049; constexpr B goal{0,1,2,3,4,5,6,7,8};
int md(int a,int b){return std::abs(a/3-b/3)+std::abs(a%3-b%3);}
int cut(int a,int b){return a/3==b/3?std::min(a%3,b%3):2+std::min(a/3,b/3);}
int enc(const B& b){int id=0;for(int x:b)id=id*9+x;return id;}
int proj(const B& pos,const G& g){int id=0;for(int t:g)id=id*9+pos[t];return id*9+pos[8];}
struct Tables{G g;std::array<std::vector<uint8_t>,16> d;uint16_t gate=0;explicit Tables(G group):g(group){
    int occ=0;for(int t:g)occ|=1<<t;gate=1<<8;for(bool change=true;change;){change=false;for(int i=0;i<9;++i)if(gate&(1<<i))for(int j=0;j<9;++j)if(md(i,j)==1&&!((gate|occ)&(1<<j))){gate|=1<<j;change=true;}}
    for(int mask=1;mask<16;++mask){auto& v=d[mask];v.assign(P,255);std::deque<int> q;int root=proj(goal,g);v[root]=0;q.push_back(root);while(!q.empty()){int s=q.front();q.pop_front();int z=s%9,tmp=s/9;G pos{};for(int i=3;i>=0;--i){pos[i]=tmp%9;tmp/=9;}for(int j=0;j<9;++j){if(md(z,j)!=1)continue;G child=pos;bool moved=false;for(int& p:child)if(p==j){p=z;moved=true;break;}int key=0;for(int p:child)key=key*9+p;key=key*9+j;int c=moved&&((mask>>cut(z,j))&1);if(int(v[s])+c<v[key]){v[key]=v[s]+c;if(c)q.push_back(key);else q.push_front(key);}}}}}
};
A bounds(const B& b,const std::vector<Tables>& t,bool dual){B pos{};int z=0;for(int i=0;i<9;++i)pos[b[i]]=i;z=pos[8];A base{},lower{},r{};for(int i=0;i<8;++i){int p=pos[i];for(int c=0;c<2;++c){if((p%3<=c)!=(i%3<=c))++base[1<<c];if((p/3<=c)!=(i/3<=c))++base[1<<(c+2)];}}for(int m=1;m<16;++m)if(std::popcount(unsigned(m))>1)for(int j=0;j<4;++j)if(m&(1<<j))base[m]+=base[1<<j];
    for(size_t i=0;i<t.size();i+=2){int keys[2]={proj(pos,t[i].g),proj(pos,t[i+1].g)};for(int m=1;m<16;++m)lower[m]=std::max(lower[m],int(t[i].d[m][keys[0]])+int(t[i+1].d[m][keys[1]]));}
    if(dual){for(size_t i=0;i<t.size();i+=2){A sum{};for(size_t j=i;j<i+2;++j){const auto& a=t[j];int gkey=0;for(int p:a.g)gkey=gkey*9+b[p];gkey=gkey*9+8;for(int m=1;m<16;++m){int v=0;if(a.gate&(1<<z))v=a.d[m][gkey];else for(int p:a.g)if(b[p]!=8){int v0=b[p];for(int c=0;c<2;++c){if((m&(1<<c))&&((p%3<=c)!=(v0%3<=c)))++v;if((m&(1<<(c+2)))&&((p/3<=c)!=(v0/3<=c)))++v;}}sum[m]+=v;}}
        if(b[8]!=8){for(int m=1;m<16;++m){for(int c=0;c<2;++c){if((m&(1<<c))&&b[8]%3<=c)++sum[m];if((m&(1<<(c+2)))&&b[8]/3<=c)++sum[m];}}}for(int m=1;m<16;++m)lower[m]=std::max(lower[m],sum[m]);}}
    // Row conflicts require extra vertical moves; column conflicts extra horizontal moves.
    for(int axis=0;axis<2;++axis){int extra=0;for(int line=0;line<3;++line){int a[3],n=0,l[3],k=0;for(int j=0;j<3;++j){int tile=b[axis?j*3+line:line*3+j];if(tile==8||(axis?tile%3:tile/3)!=line)continue;a[n++]=axis?tile/3:tile%3;}for(int j=0;j<n;++j){int* p=std::lower_bound(l,l+k,a[j]);if(p==l+k)++k;*p=a[j];}extra+=n-k;}int mask=axis?3:12;lower[mask]=std::max(lower[mask],base[mask]+2*extra);}
    for(int m=1;m<16;++m){if(lower[m]<base[m]||((lower[m]-base[m])&1))throw std::logic_error("invalid cut parity");r[m]=(lower[m]-base[m])/2;}
    r[0]=base[15];return r;
}
std::array<int,3> solve(const A& r){int axis=std::max(r[15],r[3]+r[12]);A dp{};for(int m=1;m<16;++m){dp[m]=r[m];for(int s=(m-1)&m;s;s=(s-1)&m)dp[m]=std::max(dp[m],dp[s]+dp[m^s]);}int exact=dp[15];for(;;++exact){bool ok=false;for(int a=r[1];a<=exact&&!ok;++a)for(int b=r[2];a+b<=exact&&!ok;++b)for(int c=r[4];a+b+c<=exact&&!ok;++c){int d=exact-a-b-c;if(d<r[8])continue;int x[4]={a,b,c,d};bool valid=true;for(int m=1;m<16&&valid;++m){int s=0;for(int j=0;j<4;++j)if(m&(1<<j))s+=x[j];valid=s>=r[m];}ok=valid;}if(ok)break;if(exact>40)throw std::logic_error("closure failed");}return {r[0]+2*axis,r[0]+2*dp[15],r[0]+2*exact};}
int main(){using C=std::chrono::steady_clock;auto start=C::now();std::vector<Tables> t;for(G g:{G{0,1,2,3},G{4,5,6,7},G{0,3,6,1},G{2,4,5,7}})t.emplace_back(g);std::cerr<<"tables_seconds="<<std::chrono::duration<double>(C::now()-start).count()<<'\n';
    struct State{B b;int d;};std::vector<State> q{{goal,0}};std::unordered_map<int,size_t> seen{{enc(goal),0}};for(size_t i=0;i<q.size();++i){auto [b,d]=q[i];int z=int(std::find(b.begin(),b.end(),8)-b.begin());for(int j=0;j<9;++j)if(md(z,j)==1){B c=b;std::swap(c[z],c[j]);if(seen.emplace(enc(c),q.size()).second)q.push_back({c,d+1});}}if(q.size()!=181440)throw std::logic_error("BFS coverage");
    uint64_t dual_extra=0,dual_extra_sum=0;std::array<uint64_t,6> count{},sum{},maxgain{},viol{},cons{};std::vector<std::array<int,6>> hv;hv.reserve(q.size());start=C::now();for(auto& [b,d]:q){A r=bounds(b,t,false);auto h=solve(r);auto dr=bounds(b,t,true);auto dual=solve(dr);int base=r[0]+2*std::max(r[15],r[3]+r[12]); // use true regular+LC baseline separately below
        // r[3],r[12] include directional PDBs, so compute baseline regular+plain LC explicitly.
        int lc=r[0];for(int axis=0;axis<2;++axis)for(int line=0;line<3;++line){int l[3],k=0,n=0;for(int j=0;j<3;++j){int tile=b[axis?j*3+line:line*3+j];if(tile==8||(axis?tile%3:tile/3)!=line)continue;int x=axis?tile/3:tile%3;auto p=std::lower_bound(l,l+k,x);if(p==l+k)++k;*p=x;++n;}lc+=2*(n-k);}base=std::max(lc,r[0]+2*r[15]);std::array<int,6> v{base,h[0],h[1],h[2],std::max(lc,dr[0]+2*dr[15]),dual[2]};hv.push_back(v);dual_extra+=v[5]>v[4];dual_extra_sum+=v[5]-v[4];for(int i=0;i<6;++i){viol[i]+=v[i]>d;count[i]+=v[i]>base;sum[i]+=v[i];maxgain[i]=std::max(maxgain[i],uint64_t(v[i]-base));if(v[i]<base||(i>0&&i<4&&v[i]<v[i-1])||(i==5&&(v[i]<v[3]||v[i]<v[4])))throw std::logic_error("dominance");}}
    double elapsed=std::chrono::duration<double>(C::now()-start).count();uint64_t edges=0;for(size_t i=0;i<q.size();++i){B b=q[i].b;int z=int(std::find(b.begin(),b.end(),8)-b.begin());for(int j=0;j<9;++j)if(md(z,j)==1){B c=b;std::swap(c[z],c[j]);auto k=seen.at(enc(c));++edges;for(int m=0;m<6;++m)cons[m]+=hv[i][m]>hv[k][m]+1;}}
    const char* names[]={"regular_lc","axis_budget","cut_disjoint","cut_integer","dual_scalar","dual_cut_integer"};std::cout<<"mode,states,improved,sum_h,mean_h,max_gain,bound_violations,directed_edges,consistency_violations\n";for(int i=0;i<6;++i)std::cout<<names[i]<<','<<q.size()<<','<<count[i]<<','<<sum[i]<<','<<double(sum[i])/q.size()<<','<<maxgain[i]<<','<<viol[i]<<','<<edges<<','<<cons[i]<<'\n';std::cerr<<"dual_extra="<<dual_extra<<" dual_extra_sum="<<dual_extra_sum<<"\n";std::cerr<<"eval_seconds="<<elapsed<<'\n';if(std::accumulate(viol.begin(),viol.end(),uint64_t(0)))return 1;
}
