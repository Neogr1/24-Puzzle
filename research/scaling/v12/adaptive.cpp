// 48-puzzle v11. See README.md for input convention and settings.
#include <algorithm>
#include <fstream>
#include <array>
#include <bit>
#include <chrono>
#include <cstdint>
#include <deque>
#include <iostream>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>
#include <unordered_set>
#include <sys/resource.h>
using namespace std;
using Clock=chrono::steady_clock;
constexpr int MAX=49;
using Board=array<uint8_t,MAX>;
constexpr char MOVE[]="UDLR";
struct Link{uint32_t parent;uint8_t move,side;};
using Tags=array<int16_t,37>;
struct Node{Board b;uint8_t z,prev[2];uint32_t trace;uint64_t hash;int score;Board pos{};Tags c{},d{};int md=0,gap=0;};
#include "pdb.h"
struct Puzzle{
    int pick(const Board& pos,int hole)const{
        uint64_t masks[4][92];int count[4]={};
        for(auto& a:pdb.groups)if(!(a.mask>>hole&1)){
            int k=a.value(a.index(pos))/2;
            if(k)masks[k][count[k]++]=a.mask;
        }
        uint64_t seen=0;int gap=0;
        for(int k=3;k;k--)for(int j=0;j<count[k];j++){
            auto m=masks[k][j];if(seen&m)continue;
            seen|=m;gap+=2*k;
        }
        return gap;
    }
    int estimate(const Board& pos,int hole)const{
        if(pdb.mode%10!=5)return pdb.sum(pos,hole);
        Board b=inv(pos);
        return max(pick(pos,hole),pick(b,pos[hole]));
    }
    Patterns pdb;int pass=0;
    int step[5]{};
    static constexpr int w=7,n=49;int option=0,early=0;
    struct Pick{int score,index;uint64_t hash;};
    vector<Node> live,queue;
    // Store the distance to the previous link in 13 bits. A zero field is
    // reserved for the root. Overflow on unusually wide beams uses a side list.
    struct Trail{
        vector<uint16_t> links;
        vector<pair<uint32_t,uint32_t>> far;
        auto size()const{return links.size();}
        void clear(){links.clear();far.clear();}
        void push_back(Link a){
            uint32_t p=0;
            if(a.parent!=UINT32_MAX){
                p=uint32_t(links.size())-a.parent;
                if(p>=8191){far.emplace_back(uint32_t(links.size()),a.parent);p=8191;}
            }
            links.push_back((p<<3)|(a.side<<2)|a.move);
        }
        Link operator[](uint32_t i)const{
            auto c=links[i];uint32_t p=c>>3;
            uint32_t parent=p?i-p:UINT32_MAX;
            if(p==8191){
                auto it=lower_bound(far.begin(),far.end(),make_pair(i,0u));
                if(it==far.end()||it->first!=i)throw logic_error("bad trail");
                parent=it->second;
            }
            return {parent,uint8_t(c&3),uint8_t((c>>2)&1)};
        }
    };
    Trail history;
    vector<Pick> keys;
    vector<uint64_t> memo=vector<uint64_t>(1<<17,0);
    vector<int> slotsTmp;
    uint64_t generation=0;
    int adj[MAX][4],dist[MAX][MAX],trans[MAX];
    uint64_t zob[MAX][MAX];
    explicit Puzzle(int width){if(width!=7)throw logic_error("width");
        mt19937_64 rng(123091);
        for(int p=0;p<n;p++){
            adj[p][0]=p>=w?p-w:-1;adj[p][1]=p<n-w?p+w:-1;
            adj[p][2]=p%w?p-1:-1;adj[p][3]=p%w!=w-1?p+1:-1;
            trans[p]=(p%w)*w+p/w;
            for(int q=0;q<n;q++){dist[p][q]=abs(p/w-q/w)+abs(p%w-q%w);zob[p][q]=rng();}
        }
    }
    Board goal() const{Board b{};for(int i=0;i<n;i++)b[i]=i;return b;}
    Board inv(const Board& b) const{Board out{};for(int i=0;i<n;i++)out[b[i]]=i;return out;}
    int blank(const Board& b) const{return find(b.begin(),b.begin()+n,n-1)-b.begin();}
    bool valid(const Board& b) const{
        auto a=b;sort(a.begin(),a.begin()+n);
        for(int i=0;i<n;i++)if(a[i]!=i)return false;
        int par=0,z=blank(b);
        for(int i=0;i<n;i++)if(b[i]!=n-1)for(int j=i+1;j<n;j++)if(b[j]!=n-1)par^=b[i]>b[j];
        return (par^((w%2==0)?((w-1-z/w)&1):0))==0;
    }
    uint64_t hash(const Board& b,int z) const{
        uint64_t h=zob[z][z];for(int i=0;i<n;i++)h^=zob[i][b[i]];return h;
    }
    int lis(const int* x,int k) const {
        int tails[7],l=0;
        for(int j=0;j<k;j++){int u=lower_bound(tails,tails+l,x[j])-tails;tails[u]=x[j];l=max(l,u+1);}return k-l;
    }
    struct Eval{int h,m,coherence;};
    Eval eval(const Board& b,int z) const{
        int md=0,lc=0,co=0,hole=b[z];
        Board pos=inv(b);
        for(int i=0;i<n;i++)if(i!=z){
            int t=b[i];md+=dist[i][t];
            if(i%w!=w-1&&i+1!=z){int u=b[i+1];co+=abs((t/w)-(u/w))+abs(t%w-u%w)-1;}
            if(i+w<n&&i+w!=z){int u=b[i+w];co+=abs((t/w)-(u/w))+abs(t%w-u%w)-1;}
        }
        for(int i=0;i<w;i++){
            int a[7],c[7],na=0,nc=0;
            for(int j=0;j<w;j++){
                int x=i*w+j,t=b[x];if(x!=z&&t/w==i)a[na++]=t%w;
                x=j*w+i;t=b[x];if(x!=z&&t%w==i)c[nc++]=t/w;
            }
            lc+=lis(a,na)+lis(c,nc);
        }
        int h=md+2*lc;
        // Every solution has the same parity as Manhattan distance.
        if((h-md)&1)h++;
        return {h,md,co};
    }
    bool replay(Board b,const string& s) const{
        int z=blank(b);for(char c:s){int m=find(MOVE,MOVE+4,c)-MOVE;if(m>=4||adj[z][m]<0)return false;int q=adj[z][m];swap(b[z],b[q]);z=q;}return b==goal();
    }
    string path(const Trail& hist,Link link) const{
        string a,b;for(;;){if(link.side)b+=MOVE[link.move^1];else a+=MOVE[link.move];
            if(link.parent==UINT32_MAX)break;link=hist[link.parent];}
        reverse(a.begin(),a.end());return a+b;
    }
    struct Weights{
        int16_t square[10000],single[MAX][MAX];
        int16_t pairCost[4][26][26]{};
    };
    vector<Weights> ensemble;
    const Weights* active=nullptr;
    int code[MAX][MAX]; uint8_t unit[MAX][MAX]; int safe[MAX][4];
    int squares[MAX][5][6]{},num[MAX][5]{};
    struct Offset{uint8_t forward[6]{},inverse[4]{};int16_t diff[6]{},back[4]{};int8_t man=0;bool changed=false,near=false;};
    Offset updates[49][4][49]{};
    int blend=10;
    void load(int idx,int modelId){
        auto& [square,single,pairCost]=ensemble[idx];
        ifstream f(idx==6?"../v9/dist7.txt":idx==5?"../v8/mix11_7.txt":idx==4?"../v6/a6_7.txt":"../v5/refined/phase1_7.txt");
        for(int i=0;i<n;i++)for(int t=0;t<n;t++){
            f>>single[i][t];
            unit[i][t]=12+clamp(t%w-i%w,-2,2)+5*clamp(t/w-i/w,-2,2);
            code[i][t]=4+clamp(t%w-i%w,-1,1)+3*clamp(t/w-i/w,-1,1);
        }
        int pair[625];for(auto& x:pair)f>>x;
        for(auto& x:square)f>>x;
        if(!f)throw runtime_error("missing rank data");
        for(int i=0;i<n;i++)for(int m=0;m<5;m++){
            int j=m==4?i:adj[i][m];if(m!=4)safe[i][m]=max(0,j);if(j<0)continue;
            if(idx==3)for(int k=0;k<n-w;k++)if(k%w!=w-1){
                auto hit=[&](int x){return k==x||k+1==x||k+w==x||k+w+1==x;};
                if(hit(i)||hit(j))squares[i][m][num[i][m]++]=k;
            }
        }
        auto key=[](int a,int b,int c,int e){return (((a+2)*5+b+2)*5+c+2)*5+e+2;};
        for(int m=0;m<4;m++)for(int t=0;t<25;t++)for(int u=0;u<25;u++){
            int x=t%5-2,y=t/5-2,dx=u%5-2,dy=u/5-2,d=m%2?1:-1;
            int a=d*(m<2?y:x),b=-d*(m<2?dy:dx),p=m<2?x:y,q=m<2?dx:dy;
            pairCost[m][t][u]=pair[min({key(a,p,b,q),key(a,-p,b,-q),key(b,q,a,p),key(b,-q,a,-p)})];
        }
        if(idx==3)for(int z=0;z<n;z++)for(int m=0;m<4;m++){
            int q=adj[z][m];if(q<0)continue;
            auto place=[](int i,int x){int d=x-i;return d==0?1:d==1?10:d==7?100:d==8?1000:0;};
            for(int t=0;t<n;t++){
                auto& u=updates[z][m][t];
                u.man=dist[z][t]-dist[q][t];
                u.near=abs(m<2?2*(t/w)-z/w-q/w:2*(t%w)-z%w-q%w)<5;
                u.changed=code[t][z]!=code[t][q];
                for(int k=0;k<6;k++){
                    int i=squares[z][m][k];
                    u.forward[k]=k<num[z][m]?i-i/7:36;
                    if(k<num[z][m])u.diff[k]=(code[z][t]-9)*place(i,z)+(9-code[q][t])*place(i,q);
                }
                for(int k=0;k<4;k++){
                    int i=squares[t][4][k];
                    u.inverse[k]=k<num[t][4]?i-i/7:36;
                    if(k<num[t][4])u.back[k]=(code[t][z]-code[t][q])*place(i,t);
                }
            }
        }
    }
    int around(const Board& b,int i,int t,int z)const{
        int val=0;
        const int row=unit[i][t];
        #pragma GCC unroll 4
        for(int m=0;m<4;m++){
            int j=safe[i][m];
            int col=unit[j][b[j]];
            val+=active->pairCost[m][row][(adj[i][m]<0||j==z)?25:col];
        }
        return val;
    }
    int inversePairs(const Board& b,int i,int t,int old,int z)const{
        int val=0;
        int x=unit[i][t],y=unit[i][old];
        #pragma GCC unroll 4
        for(int m=0;m<4;m++){
            int j=safe[i][m],col=unit[j][b[j]];
            col=(adj[i][m]<0||j==z)?25:col;
            val+=active->pairCost[m][x][col]-active->pairCost[m][y][col];
        }
        return val;
    }
    int full(const Board& b,int z,Tags& tags)const{ Board c{};
        int val=0;
        for(int i=0;i<n;i++){
            c[i]=i==z?9:code[i][b[i]];
            if(i==z)continue;
            val+=active->single[i][b[i]];
            for(int m:{1,3}){int j=adj[i][m];if(j>=0&&j!=z)val+=active->pairCost[m][unit[i][b[i]]][unit[j][b[j]]];}
        }
        for(int i=0;i<n-w;i++)if(i%w!=w-1){int key=c[i]+10*c[i+1]+100*c[i+w]+1000*c[i+w+1];tags[i-i/w]=key;val+=active->square[key];}
        return val;
    }
    int initScore(Node& a,int rank)const{
        a.pos=inv(a.b);
        int v=full(a.b,a.z,a.c);
        v+=full(a.pos,a.b[a.z],a.d);
        return 10*v;
    }
    __attribute__((always_inline)) inline int delta(const Node& a,int q,int m)const{
        int z=a.z,t=a.b[q],h=a.b[z];

        int v=active->single[z][t]-active->single[q][t];
        v+=around(a.b,z,t,q)-around(a.b,q,t,z);
        const auto& u=updates[z][m][t];
        const auto& sq=active->square;
        #pragma GCC unroll 6
        for(int k=0;k<6;k++){
            int p=u.forward[k],old=a.c[p],now=old+u.diff[k];
            v+=sq[now]-sq[old];
        }
        v+=active->single[t][z]-active->single[t][q];
        if(u.near)v+=inversePairs(a.pos,t,z,q,h);
        if(u.changed){
            #pragma GCC unroll 4
            for(int k=0;k<4;k++){
                int p=u.inverse[k],old=a.d[p],now=old+u.back[k];
                v+=sq[now]-sq[old];
            }
        }
        return a.score+10*v;
    }
    struct Move{uint64_t hash;int parent,md,score;uint8_t m,q;int gap=0;};
    vector<Move> moves;
    inline void materialize(Node& c,const Node& a,const Move& e,int side)const{
        int z=a.z,q=e.q,t=a.b[q],h=a.b[z];
        c=a;c.md=e.md;c.gap=e.gap;swap(c.b[z],c.b[q]);c.z=q;c.prev[side]=e.m;
        c.pos[t]=z;c.pos[h]=q;c.hash=e.hash;c.score=e.score;
        const auto& u=updates[z][e.m][t];
        #pragma GCC unroll 6
        for(int k=0;k<6;k++)c.c[u.forward[k]]+=u.diff[k];
        if(u.changed){
            #pragma GCC unroll 4
            for(int k=0;k<4;k++)c.d[u.inverse[k]]+=u.back[k];
        }
    }
    struct Answer{string path;uint64_t expanded=0;};
    Answer beam(const Board& b,int width,int first,int period,int upper,int rank,Clock::time_point end,bool tabu=false,int startZ=-1){
        Answer out;
        auto target=goal();
        if(b==target)return out;
        Node root{b,uint8_t(startZ<0?blank(b):startZ),{255,255},UINT32_MAX,0,0};
        // A relative permutation and its inverse give the same Manhattan sum.
        // Exclude the current hole even when a slice ends away from the corner.
        {
            for(int i=0;i<n;i++)if(i!=root.z)root.md+=dist[i][b[i]];
            if(root.md>=upper)return out;
        }
        int zero=0;
        if(early&&upper<500&&blend==10){
            Node home{goal(),uint8_t(n-1)};zero=initScore(home,rank);
        }
        root.score=initScore(root,rank);root.hash=hash(b,root.z);
        int stage=pdb.mode/10;
        bool on=stage<4&&pdb.mode&&(stage==0||(stage==1&&pass<4)||(stage==2&&pass>=4)||(stage==3&&pass%3==0));
        if(on)root.gap=pdb.sum(root.pos,root.b[root.z]);
        auto& cur=live;auto& next=queue;
        if(int(cur.size())<width)cur.resize(width);cur[0]=root;
        vector<int> order{0};order.reserve(width);
        if(int(next.size())<width)next.resize(width);if(int(moves.size())<width*4)moves.resize(width*4);
        auto& hist=history;hist.clear();keys.reserve(width*4);
        int size=1;while(size<width*8)size*=2;slotsTmp.resize(size);auto& slots=slotsTmp;
        int side=0; auto& visited=memo;
        generation+=0x9e3779b97f4a7c15ULL;

        const uint64_t mask=0xdb4f0b9175ae2165ULL;
        for(int depth=0;depth<upper-1&&!order.empty();depth++){
            bool flip=first<0?(depth==0||depth==-first):(depth==first||(period&&depth>first&&(depth-first)%period==0));
            if(flip)side^=1;
            keys.clear();fill(slots.begin(),slots.end(),-1);
            for(int at:order){auto& a=cur[at];
                if((out.expanded&63)==0&&Clock::now()>=end)return out;
                if(flip){int z=a.b[a.z];swap(a.b,a.pos);swap(a.c,a.d);a.z=z;a.hash=hash(a.b,z);if(on)a.gap=pdb.sum(a.pos,a.b[a.z]);}
                ++out.expanded;
                if(tabu){auto key=(a.hash^generation)^(side?mask:0);visited[key&(visited.size()-1)]=key;}
                for(int m=0;m<4;m++){
                    int q=adj[a.z][m];if(q<0||m==(a.prev[side]^1))continue;
                    int md=0;
                    {
                        int tile=a.b[q];
                        md=a.md+updates[a.z][m][tile].man;
                        // The cap is exclusive, including in the equal-length repair pass.
                        if(md+depth+1>=upper)continue;
                    }
                    int z=a.z,t=a.b[q],h=a.b[z];
                    uint64_t hash1=a.hash^zob[z][z]^zob[q][q]^zob[z][h]^zob[q][t]^zob[z][t]^zob[q][h];
                    auto key=(hash1^generation)^(side?mask:0);
                    if(tabu&&visited[key&(visited.size()-1)]==key)continue;
                    int slot=hash1&(size-1);
                    if(!md){
                        Board test=a.b;swap(test[z],test[q]);
                        if(test==target){
                            out.path=path(hist,{a.trace,uint8_t(m),uint8_t(side)});
                            if((startZ<0&&!replay(b,out.path))||int(out.path.size())!=depth+1)throw logic_error("replay");
                            return out;
                        }
                    }
                    while(slots[slot]!=-1){
                        const auto& x=moves[slots[slot]];
                        if(x.hash==hash1&&x.q==q){
                            Board test=a.b;swap(test[z],test[q]);
                            const auto& parent=cur[x.parent];Board other=parent.b;
                            swap(other[parent.z],other[q]);
                            if(test==other)break;
                        }
                        slot=(slot+1)&(size-1);
                    }
                    if(slots[slot]!=-1)continue;
                    int score=delta(a,q,m);
#ifdef VERIFY
                    Node c;materialize(c,a,{hash1,at,md,score,uint8_t(m),uint8_t(q)},side);
                    int mdCheck=0;for(int i=0;i<n;i++)if(i!=c.z)mdCheck+=dist[i][c.b[i]];
                    Node copy=c;if(c.md!=mdCheck||c.score!=initScore(copy,rank)||c.hash!=hash(c.b,c.z)||copy.c!=c.c||copy.d!=c.d)throw logic_error("delta");
#endif
                    // Learned rejection threshold. It can prune valid improvements.
                    if(zero){
                        int left=upper-depth-2;
                        int bound=left*(active!=&ensemble[4]?7850:7900);
                        int tol=early==1?50000:early==2?30000:early==3?15000:early==4?5000:early==5?-5000:early==6?16000:early==7?8000:early==8?0:20000;
                        if(early>=6)bound-=(left>70?(left-70)*500:0);
                        int gate=bound+max(tol,16000-left*800);
                        if(score-zero>gate)continue;
                    }
                    int gap=0;
                    if(on){
                        gap=a.gap+pdb.delta(a.pos,h,t,q,z);
                        if(pdb.mode%10==1&&md+gap+depth+1>=upper)continue;
#ifdef VERIFY
                        if(gap!=pdb.sum(c.pos,h))throw logic_error("pdb delta");
#endif
                    }
                    moves[keys.size()]={hash1,at,md,score,uint8_t(m),uint8_t(q),gap};
                    slots[slot]=int(keys.size());keys.push_back({score+pdb.weight*gap,int(keys.size()),hash1});
                }
            }
            if(int(keys.size())>width){
                auto cmp=[](const Pick& a,const Pick& b){return a.score!=b.score?a.score<b.score:a.hash<b.hash;};
                nth_element(keys.begin(),keys.begin()+width,keys.end(),cmp);keys.resize(width);
            }
            if(hist.size()+keys.size()>16000000)return out;
            order.clear();
            for(auto k:keys){
                const auto& e=moves[k.index];
                auto& a=next[order.size()];materialize(a,cur[e.parent],e,side);
                order.push_back(int(order.size()));
                hist.push_back({a.trace,a.prev[side],uint8_t(side)});a.trace=hist.size()-1;
            }
            cur.swap(next);
        }
        return out;
    }
    void polish(const Board& b,Answer& ans,Clock::time_point end,int& passes){
        mt19937 rng(131);
        mt19937 local(738113);
        for(int step=0;step<4000 && Clock::now()<end;step++){
            int len=ans.path.size();if(len<8)break;
            vector<Board> chain{b};
            vector<int> zs{blank(b)};
            for(char ch:ans.path){
                int z=zs.back(),q=adj[z][find(MOVE,MOVE+4,ch)-MOVE];
                Board t=chain.back();swap(t[z],t[q]);chain.push_back(t);zs.push_back(q);
            }
            int kind=option%10;
            int span=min(len,24+int(rng()%99)),best=-10000,lo=0;
            if(kind==2)span=min(len,50+int(rng()%120));
            if(kind==3)span=min(len,18+int(rng()%55));
            if(kind>=4)span=min(len,32+int(rng()%130));
            Board rel{};
            // Relabel a start slice by target positions at its other endpoint.
            for(int sample=0;sample<12;sample++){
                int i=rng()%(len-span+1);
                if(sample==0&&step%3==0)i=len-span;
                Board p=inv(chain[i+span]),r{};
                int md=0;
                for(int j=0;j<n;j++){
                    r[j]=p[chain[i][j]];
                    if(j!=zs[i])md+=dist[j][r[j]];
                }
                int slack=span-md+int(rng()%12);
                if(kind>=4){
                    Node trial{r,uint8_t(zs[i])};
                    active=&ensemble[5];
                    int raw=initScore(trial,0);
                    if(kind==4||kind==5)slack=-raw/1000+int(local()%40);
                    if(kind==6||kind==7)slack=-raw/1000+md*4+int(local()%50);
                    if(kind==8)slack=-raw/1000+md*7+int(local()%42);
                }
                if(pdb.mode/10>=5){
                    const int gap=estimate(inv(r),r[zs[i]]);
                    slack-=gap*(pdb.weight/1000);
                }
                if(slack>best)best=slack,lo=i,rel=r;
            }
            if(rel==goal()){ans.path.erase(lo,span);continue;}
            int width=64<<(step%5);
            int first=step%2?0:1000;
            if(step%3)first=(step%2?1:-1)*(2+int(rng()%(span/2)));
            bool neutral=step%7==0;
            // Preserve the v7 sequence of window samples.
            rng();rng();int rank=0;
            active=&ensemble[3];
            if(kind){
                if(step%3!=0)active=&ensemble[step%3==1?5:6];
                if(kind==5||kind==7)first=step%2?0:1000;
                early=step%4==3?4:5;
                if(option>=10)width=64+(step%6)*48;
            }
            auto part=beam(rel,width,first,0,span+neutral,rank,end,true,zs[lo]);
            ++passes;ans.expanded+=part.expanded;
            if(!part.path.empty()){
                ans.path.replace(lo,span,part.path);
                if(!replay(b,ans.path))throw logic_error("window");
            }
        }
    }
    Board advance(Board a,const string& path,bool backward)const{
        int z=blank(a);
        for(int i=0;i<int(path.size());i++){
            char ch=path[backward?path.size()-1-i:i];
            int m=(find(MOVE,MOVE+4,ch)-MOVE)^int(backward);
            int q=adj[z][m];if(q<0)throw logic_error("stem");
            swap(a[z],a[q]);z=q;
        }
        return a;
    }
    Answer solve(const Board& b,int arm,double seconds,int& passes){
        Answer ans;passes=0; fill_n(step,5,0);
        mt19937 rng(73812),jump(218);
        string champion;
        int stall=0;
        vector<string> shelf;
        int choice=1,walk=2,ranker=1;
        constexpr int cycle=11;
        early=5;
        int cadence=0;
        mt19937 pick(183023);
        Node identity{goal(),uint8_t(n-1)};
        blend=10;active=&ensemble[4];const int s1=initScore(identity,0);
        active=&ensemble[3];const int s2=initScore(identity,0);

        auto end=Clock::now()+chrono::duration_cast<Clock::duration>(chrono::duration<double>(seconds));
        if(b==goal())return ans;
        int lb=max(eval(b,blank(b)).h,eval(inv(b),n-1).h);
        for(int j=0;j<1200;j++){
            if(j==1||j==4||j==24||j==96)step[j==1?0:j==4?1:j==24?2:3]=champion.size();
            if(Clock::now()>=end||(!ans.path.empty()&&int(ans.path.size())==lb))break;
            int round=j/24;
            // Rotate cutoff/model combinations after each block of repairs.
            static constexpr int cutoffs[]={5,4,8,5,3,7};
            early=(cycle==1||cycle==2||cycle==3)?5:cutoffs[round%6];
            if(cycle==2||cycle==5)cadence=2;
            if(cycle==3||cycle==6)cadence=1;
            if(cycle>12){early=(cycle/1000)%10;cadence=cycle/10000;}
            else if(cycle>=7){
                ranker=(round%3==1)?0:1;
                choice=(round%3==1)?0:1;
                if(cycle==8)cadence=2;
                if(cycle==9)cadence=1;
                if(cycle==10)cadence=round%3;
                if(cycle==11)walk=(round%3==2)?6:2;
                if(cycle==12)early=(round%3==0)?5:4;
            }
            // Revert to the shortest verified solution after a stall.
            if(!champion.empty()&&(stall>=((walk==3||walk==4)?18:9))){
                ans.path=champion;
                if(walk==5&&!shelf.empty())ans.path=shelf[jump()%shelf.size()];
                stall=0;
            }
            int up=ans.path.empty()?1000:int(ans.path.size());
            if(!ans.path.empty()&&Clock::now()>=end-chrono::milliseconds(int(seconds*(100))))break;
            int variant=0;
            int first=j%2?0:1000;
            if(j>=2)first=(j%2?1:-1)*(j<20?25+3*j:4+(j*29)%71);
            int width=j<2?160:256+j*35;
            int model=4;
            if(ranker==1||(ranker==2&&j%2)||(ranker==3&&j>=4))model=5;
            if(model==4)model=6;
            active=&ensemble[model];
            bool repair=j>=4&&up<1000;
            bool neutral=repair&&j%3!=0;
            int lhs=0,rhs=0;
            string head,tail;
            int z=-1;
            Board rel=b;
            if(repair){
                int cut=8+rng()%max(1,up*60/100);
                cut=min(cut,max(0,up-20));
                // Use the fit only for ordering possible cuts within the same pass.
                if(choice){
                    auto saved=active;
                    int trials=pdb.mode/10==6?8:choice==1?3:choice==2?8:choice==3?24:6;
                    double best=-1e9;
                    for(int it=0;it<trials;it++){
                        int k=it?8+pick()%max(1,up*60/100):cut;
                        if(choice==9)k=up/4+pick()%max(1,up*55/100);
                        k=min(k,max(0,up-20));
                        string x=j%2?ans.path.substr(0,k):string();
                        string y=j%2?string():ans.path.substr(up-k);
                        Board st=advance(b,x,false),tar=inv(advance(goal(),y,true)),r{};
                        int hole=blank(st),md=0,live=0,diag=0,far=0;
                        int span=up-k;
                        for(int i=0;i<n;i++){
                            r[i]=tar[st[i]];if(i==hole)continue;
                            int d=dist[i][r[i]];md+=d;live+=d>0;diag+=(i/w!=r[i]/w&&i%w!=r[i]%w);far+=d*d;
                        }
                        Node a{r,uint8_t(hole)};
                        active=&ensemble[4];double cost1=(initScore(a,0)-s1)*.0001;
                        active=&ensemble[3];double cost2=(initScore(a,0)-s2)*.0001;
                        static const double c[]={
#include "../v8/weights.inc"
                        };
                        double val=c[0]*span+c[1]*md+c[2]*live+c[3]*diag+c[4]*far+c[5]*cost1+c[6]*cost2+
                            (c[7]*span+c[8]*live+c[9]*(span-md))*span/100.;
                        if(choice==4)val=span*.8-cost1;
                        if(choice==5)val=span*.85-cost1;
                        if(choice==6)val=span*.75-cost1;
                        if(choice==7)val-=.007*span;
                        if(choice==8)val+=.007*span;
                        if(pdb.mode/10>=4){
                            int gap=estimate(a.pos,a.b[a.z]);
                            val-=gap*(pdb.weight*.00005);
                        }
                        if(val>best){cut=k;best=val;}
                    }
                    active=saved;
                }
                // Preserve one end, then search from the other end back to the cut.
                if(j%2)lhs=cut;else rhs=cut;
                // Every third block leaves the opposite end free, as in v8.
                if(up>90&&round%3!=0){
                    mt19937_64 dice(312+j);
                    int extra=min(up-cut-30,int(dice()%80));
                    if(lhs)rhs=extra;else lhs=extra;
                }
                head=ans.path.substr(0,lhs);tail=ans.path.substr(up-rhs);
                Board a=advance(b,head,false),p=inv(advance(goal(),tail,true));
                z=blank(a);for(int i=0;i<n;i++)rel[i]=p[a[i]];
                up-=lhs+rhs;
                first=j%2?0:1000;
                width=144+(j%9)*85;
                if(cadence==1)width=80+(j%8)*31;
                if(cadence==2)width=144+(j%7)*50;
            }
            int budget=up+neutral;
            if(repair&&walk&&walk!=8&&j%((walk==2||walk==4)?2:4)==0){
                int extra=(walk==6?4:walk==7?6:2);
                budget=min(up+extra+1,int(champion.size())+extra+1-lhs-rhs);
            }
            pass=j;auto got=beam(rel,width,first,0,budget,variant,end,true,z);
            if(!got.path.empty()){
                got.path=head+got.path+tail;
                if(!replay(b,got.path))throw logic_error("crossover");

            }
            ++passes;ans.expanded+=got.expanded;
            stall++;
            if(!got.path.empty()){
                ans.path=move(got.path);
                if(champion.empty()||champion.size()>ans.path.size()){
                    champion=ans.path;stall=0;shelf.clear();
                }
                if(champion.size()==ans.path.size()){
                    if(walk==5)shelf.push_back(ans.path);
                    if(jump()%2)champion=ans.path;
                }
            }
        }
        pass=999;ans.path=champion;step[4]=champion.size();
        if(!ans.path.empty()&&int(ans.path.size())>lb)polish(b,ans,end,passes);
        return ans;
    }
};
int main(int argc,char**argv){
    if(argc!=4)return 2;
    int w=stoi(argv[1]);double seconds=stod(argv[2]);
    if(w!=7||seconds<=0)return 2;
    auto load=Clock::now();Puzzle p(w);p.option=5;p.pdb.load(stoi(argv[3]));
    int arg=106;
    p.ensemble.resize(7);for(int i:{3,4,5,6})p.load(i,arg%10);
    cerr<<"setup seconds="<<chrono::duration<double>(Clock::now()-load).count()<<" groups="<<p.pdb.groups.size()<<"\n";
    cout<<"case,arm,lower,length,seconds,expanded,passes,rss_kib,first,four,block,ninety,pre,path\n";
    int id,arm;
    while(cin>>id>>arm){
        Board b{};int t;for(int i=0;i<p.n;i++){if(!(cin>>t)||t<0||t>=p.n)return 2;b[i]=t;}
        if(!p.valid(b)||arm!=1)return 2;
        auto start=Clock::now();int lower=max(p.eval(b,p.blank(b)).h,p.eval(p.inv(b),p.n-1).h);
        fill(p.memo.begin(),p.memo.end(),0);p.generation=0;
        p.blend=10;
        int passes;auto ans=p.solve(b,arm,seconds,passes);
        double elapsed=chrono::duration<double>(Clock::now()-start).count();
        int length=ans.path.empty()&&b!=p.goal()?-1:int(ans.path.size());
        if(length>=0&&(!p.replay(b,ans.path)||length<lower))throw logic_error("invalid solve");
        rusage u{};getrusage(RUSAGE_SELF,&u);
        cout<<id<<','<<arm<<','<<lower<<','<<length<<','<<elapsed<<','<<ans.expanded<<','<<passes<<','<<([]{ifstream f("/proc/self/status");string k;long size;while(f>>k){if(k=="VmHWM:"){f>>size;return size;}getline(f,k);}return -1L;})()<<','<<p.step[0]<<","<<p.step[1]<<","<<p.step[2]<<","<<p.step[3]<<","<<p.step[4]<<","<<ans.path<<endl;
    }
    return 0;
}
