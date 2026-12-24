// v7, CPU-only alternating repair of an incumbent path. Run from research/scaling/v7.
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
struct Node{Board b;uint8_t z,prev[2];uint32_t trace;uint64_t hash;int score;Board pos{},c{},d{};int md=0;};
struct Group{
    array<int,3> t;vector<uint8_t> d;
};
struct Puzzle{
    int w,n,option=0;
    struct Pick{int score,index;uint64_t hash;};
    vector<Node> live,queue;
    vector<Link> history;
    vector<Pick> keys;
    vector<uint64_t> memo=vector<uint64_t>(1<<17,0);
    vector<int> slotsTmp;
    uint64_t generation=0;
    int adj[MAX][4],dist[MAX][MAX],trans[MAX];
    uint64_t zob[MAX][MAX];
    struct Style{int md,active,diag,square,axis,edge,lc,co,join,tilt;};
    static constexpr Style styles[]={
        {100,0,0,0,0,0,180,3,0,0},
        {100,35,0,0,0,0,180,4,0,0},
        {100,60,0,0,0,0,180,4,0,0},
        {100,45,45,0,0,0,180,4,0,0},
        {100,55,65,5,0,0,180,4,0,0},
        {100,40,40,0,10,0,130,1,0,0},
        {100,60,60,0,10,0,90,0,0,0},
        {100,35,40,0,12,0,65,0,20,0},
        {100,55,60,0,15,0,90,1,15,0},
        {100,55,65,5,0,0,90,0,0,0},
        {100,45,45,0,8,0,60,0,0,4},
        {100,45,45,0,8,0,60,0,0,-4},
        {100,45,45,0,8,12,80,0,0,0},
        {100,60,60,0,8,0,60,0,0,0},
        {100,50,50,0,12,0,30,0,0,0},
        {100,60,60,0,0,0,75,0,0,0},
        {100,60,60,0,6,0,40,0,-15,0},
        {100,55,55,0,5,0,90,0,0,0}
    };
    int cost[size(styles)][MAX][MAX];
    array<int,MAX> group;
    explicit Puzzle(int width):w(width),n(w*w){
        mt19937_64 rng(123091);
        for(int p=0;p<n;p++){
            adj[p][0]=p>=w?p-w:-1;adj[p][1]=p<n-w?p+w:-1;
            adj[p][2]=p%w?p-1:-1;adj[p][3]=p%w!=w-1?p+1:-1;
            trans[p]=(p%w)*w+p/w;
            for(int q=0;q<n;q++){dist[p][q]=abs(p/w-q/w)+abs(p%w-q%w);zob[p][q]=rng();}
        }
        for(int i=0;i<n;i++)for(int t=0;t<n;t++){
            int d=dist[i][t],diag=(i/w!=t/w&&i%w!=t%w);
            int x=abs(i/w-t/w),y=abs(i%w-t%w);
            int edge=(i/w==0||i/w==w-1)+(i%w==0||i%w==w-1);
            for(int r=0;r<int(size(styles));r++){
                auto f=styles[r];
                cost[r][i][t]=f.md*d-f.active*(d>0)-f.diag*diag+f.square*d*d
                    +f.axis*(x*x+y*y)+f.edge*edge*(d>0)+f.tilt*d*dist[t][n-1];
            }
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
    string path(const vector<Link>& hist,Link link) const{
        string a,b;for(;;){if(link.side)b+=MOVE[link.move^1];else a+=MOVE[link.move];
            if(link.parent==UINT32_MAX)break;link=hist[link.parent];}
        reverse(a.begin(),a.end());return a+b;
    }
    int16_t local[MAX][4][MAX][MAX]{};
    int residual[MAX][MAX]{};
    void tables(){
        static const int c6[]={
#include "../v4/rank6.inc"
        };
        static const int c7[]={
#include "../v4/rank7.inc"
        };
        const int* c=w==6?c6:c7;
        auto key=[](int a,int u,int b,int v){return ((a+2)*5+u+2)*25+(b+2)*5+v+2;};
        auto cap=[](int a){return clamp(a,-2,2);};
        for(int i=0;i<n;i++)for(int t=0;t<n;t++){
            int x=abs(i%w-t%w),y=abs(i/w-t/w);
            residual[i][t]=c[max(x,y)*7+min(x,y)];
            for(int m=0;m<4;m++){
                int j=adj[i][m];if(j<0)continue;
                for(int r=0;r<n;r++){
                    if(i==t&&j==r)continue;
                    int d=m%2?1:-1;
                    int a=cap(d*(m<2?t/w-i/w:t%w-i%w)),b=cap(-d*(m<2?r/w-j/w:r%w-j%w));
                    int u=cap(m<2?t%w-i%w:t/w-i/w),v=cap(m<2?r%w-j%w:r/w-j/w);
                    local[i][m][t][r]=c[49+min({key(a,u,b,v),key(a,-u,b,-v),key(b,v,a,u),key(b,-v,a,-u)})];
                }
            }
        }
    }
    int extra(int i,int t,int z,const Board& b)const{
        int h=0;
        for(int m=0;m<4;m++){
            int j=adj[i][m];if(j>=0&&j!=z)h+=local[i][m][t][b[j]];
        }
        return h;
    }
    int coef=0,tile=0,mode=0;
    int priority(const Board& b,int z,int rank) const {
        auto f=styles[rank];
        int score=0;
        for(int i=0;i<n;i++)if(i!=z){
            score+=cost[rank][i][b[i]];
            for(int q:adj[i])if(q>i&&q!=z)
                score+=f.co*(dist[b[i]][b[q]]-1)-f.join*(i!=b[i]&&q!=b[q]);
        }
        for(int j=0;j<w;j++)score+=f.lc*(line(b,z,j*w,true)+line(b,z,j,false));
        int ep=0,et=0;
        for(int i=0;i<n;i++)if(i!=z)ep+=extra(i,b[i],z,b),et+=residual[i][b[i]];
        return 10*score+coef*(ep/2)+tile*et;
    }
    // Only the line entered or left by the moved tile can change its LIS penalty.
    int line(const Board& b,int blank,int t,bool vertical)const{
        int x[7],k=0;
        for(int j=0;j<w;j++){
            int p=vertical?t/w*w+j:j*w+t%w;
            if(p==blank)continue;
            if(vertical && b[p]/w==t/w)x[k++]=b[p]%w;
            if(!vertical && b[p]%w==t%w)x[k++]=b[p]/w;
        }
        return lis(x,k);
    }
    int update(const Node& a,const Node& c,int rank)const{
        int z=a.z,q=c.z,t=a.b[q];
        bool v=z/w!=q/w;
        int change=0;
        if(v?(t/w==z/w||t/w==q/w):(t%w==z%w||t%w==q%w))
            change=line(c.b,q,t,v)-line(a.b,z,t,v);
        auto f=styles[rank];
        int score=f.lc*change+cost[rank][z][t]-cost[rank][q][t];
        if(f.co||f.join){
            for(int p:adj[q])if(p>=0&&p!=z)score-=f.co*(dist[t][a.b[p]]-1)-f.join*(q!=t&&a.b[p]!=p);
            for(int p:adj[z])if(p>=0&&p!=q)score+=f.co*(dist[t][c.b[p]]-1)-f.join*(z!=t&&c.b[p]!=p);
        }
        int diff=tile*(residual[z][t]-residual[q][t]);
        if(coef)diff+=coef*(extra(z,t,q,c.b)-extra(q,t,z,a.b));
        return a.score+10*score+diff;
    }
    struct Weights{
        int square[10000],single[MAX][MAX];
        int16_t pairCost[MAX][4][MAX][MAX]{};
    };
    vector<Weights> ensemble;
    const Weights* active=nullptr;
    bool bounded=false,chosen=false; int code[MAX][MAX],policy=0;
    int squares[MAX][5][6]{},num[MAX][5]{};
    int blend=0,useReverse=1,quad=1,pairOn=1;
    void load(int idx,int modelId){
        auto& [square,single,pairCost]=ensemble[idx];
        ifstream f(idx==4?"../v6/a"+to_string(modelId)+"_"+to_string(w)+".txt":"../v5/"+(idx>=2?string("refined/"):string())+(idx%2?"phase"+to_string(idx%2)+"_":string("lut"))+to_string(w)+".txt");
        for(int i=0;i<n;i++)for(int t=0;t<n;t++){
            f>>single[i][t];
            code[i][t]=4+clamp(t%w-i%w,-1,1)+3*clamp(t/w-i/w,-1,1);
        }
        int pair[625];for(auto& x:pair)f>>x;
        for(auto& x:square)f>>x;
        if(!f)throw runtime_error("missing rank data");
        for(int i=0;i<n;i++)for(int m=0;m<5;m++){
            int j=m==4?i:adj[i][m];if(j<0)continue;
            if(!idx)for(int k=0;k<n-w;k++)if(k%w!=w-1){
                auto hit=[&](int x){return k==x||k+1==x||k+w==x||k+w+1==x;};
                if(hit(i)||hit(j))squares[i][m][num[i][m]++]=k;
            }
            if(m==4)continue;
            auto key=[](int a,int b,int c,int e){auto C=[](int x){return clamp(x,-2,2)+2;};return ((C(a)*5+C(b))*5+C(c))*5+C(e);};
            for(int t=0;t<n;t++)for(int u=0;u<n;u++){
                int x=t%w-i%w,y=t/w-i/w,dx=u%w-j%w,dy=u/w-j/w,d=m%2?1:-1;
                int a=d*(m<2?y:x),b=-d*(m<2?dy:dx),p=m<2?x:y,q=m<2?dx:dy;
                pairCost[i][m][t][u]=pair[min({key(a,p,b,q),key(a,-p,b,-q),key(b,q,a,p),key(b,-q,a,-p)})];
            }
        }
    }
    int sq(const Board& c,int i)const{return active->square[c[i]+10*c[i+1]+100*c[i+w]+1000*c[i+w+1]];}
    int around(const Board& b,int i,int z)const{
        int val=0;
        for(int m=0;m<4;m++){int j=adj[i][m];if(j>=0&&j!=z)val+=active->pairCost[i][m][b[i]][b[j]];}
        return val;
    }
    int full(const Board& b,int z,Board& c)const{
        int val=0;
        for(int i=0;i<n;i++){
            c[i]=i==z?9:code[i][b[i]];
            if(i==z)continue;
            val+=active->single[i][b[i]];
            if(pairOn)for(int m:{1,3}){int j=adj[i][m];if(j>=0&&j!=z)val+=active->pairCost[i][m][b[i]][b[j]];}
        }
        if(quad)for(int i=0;i<n-w;i++)if(i%w!=w-1)val+=sq(c,i);
        return val;
    }
    int initScore(Node& a,int rank)const{
        a.pos=inv(a.b);
        int v=full(a.b,a.z,a.c);
        if(useReverse)v+=full(a.pos,a.b[a.z],a.d);
        else v*=2;
        return (10-blend)*priority(a.b,a.z,rank)+blend*v;
    }
    int delta(const Node& a,Node& c,int rank,int m)const{
        int z=a.z,q=c.z,t=a.b[q],h=a.b[z];
        c.pos[t]=z;c.pos[h]=q;
        int v=active->single[z][t]-active->single[q][t];
        if(pairOn)v+=around(c.b,z,q)-around(a.b,q,z);
        c.c[z]=code[z][t];c.c[q]=9;
        if(quad)for(int k=0;k<num[z][m];k++){
            int i=squares[z][m][k];v+=sq(c.c,i)-sq(a.c,i);
        }
        if(useReverse){
            v+=active->single[t][z]-active->single[t][q];
            if(pairOn)v+=around(c.pos,t,h)-around(a.pos,t,h);
            c.d[t]=code[t][z];
            if(quad)for(int k=0;k<num[t][4];k++){
                int i=squares[t][4][k];v+=sq(c.d,i)-sq(a.d,i);
            }
        }else v*=2;
        return a.score+blend*v+(blend==10?0:(10-blend)*(update(a,c,rank)-a.score));
    }
    struct Answer{string path;uint64_t expanded=0;};
    Answer beam(const Board& b,int width,int first,int period,int upper,int rank,Clock::time_point end,bool tabu=false,int startZ=-1){
        Answer out;
        auto target=goal();
        if(b==target)return out;
        Node root{b,uint8_t(startZ<0?blank(b):startZ),{255,255},UINT32_MAX,0,0};
        // A relative permutation and its inverse give the same Manhattan sum.
        // Exclude the current hole even when a slice ends away from the corner.
        if(bounded){
            for(int i=0;i<n;i++)if(i!=root.z)root.md+=dist[i][b[i]];
            if(root.md>=upper)return out;
        }
        root.score=initScore(root,rank);root.hash=hash(b,root.z);
        auto& cur=live;auto& next=queue;
        cur.clear();cur.reserve(width);cur.push_back(root);
        if(int(next.size())<width*4)next.resize(width*4);
        auto& hist=history;hist.clear();keys.reserve(width*4);
        int size=1;while(size<width*8)size*=2;slotsTmp.resize(size);auto& slots=slotsTmp;
        int side=0; auto& visited=memo;
        generation+=0x9e3779b97f4a7c15ULL;

        const uint64_t mask=0xdb4f0b9175ae2165ULL;
        for(int depth=0;depth<upper-1&&!cur.empty();depth++){
            bool flip=first<0?(depth==0||depth==-first):(depth==first||(period&&depth>first&&(depth-first)%period==0));
            if(flip)side^=1;
            keys.clear();fill(slots.begin(),slots.end(),-1);
            for(auto& a:cur){
                if((out.expanded&63)==0&&Clock::now()>=end)return out;
                if(flip){int z=a.b[a.z];a.b=inv(a.b);a.z=z;a.score=initScore(a,rank);a.hash=hash(a.b,z);}
                ++out.expanded;
                if(tabu){auto key=(a.hash^generation)^(side?mask:0);visited[key&(visited.size()-1)]=key;}
                for(int m=0;m<4;m++){
                    int q=adj[a.z][m];if(q<0||m==(a.prev[side]^1))continue;
                    int md=0;
                    if(bounded){
                        int tile=a.b[q];
                        md=a.md+dist[a.z][tile]-dist[q][tile];
                        // The cap is exclusive, including in the equal-length repair pass.
                        if(md+depth+1>=upper)continue;
                    }
                    int z=a.z,t=a.b[q],h=a.b[z];
                    uint64_t hash1=a.hash^zob[z][z]^zob[q][q]^zob[z][h]^zob[q][t]^zob[z][t]^zob[q][h];
                    auto key=(hash1^generation)^(side?mask:0);
                    if(tabu&&visited[key&(visited.size()-1)]==key)continue;
                    int slot=hash1&(size-1);
                    while(slots[slot]!=-1&&next[slots[slot]].hash!=hash1)slot=(slot+1)&(size-1);
                    Node& c=next[keys.size()];c=a;c.md=md;swap(c.b[c.z],c.b[q]);c.z=q;c.prev[side]=m;
                    c.hash=hash1;
                    if(c.b==target){out.path=path(hist,{a.trace,uint8_t(m),uint8_t(side)});
                        if((startZ<0&&!replay(b,out.path))||int(out.path.size())!=depth+1)throw logic_error("replay");return out;}
                    while(slots[slot]!=-1&&(next[slots[slot]].b!=c.b||next[slots[slot]].z!=c.z))slot=(slot+1)&(size-1);
                    if(slots[slot]!=-1)continue;
                    c.score=delta(a,c,rank,m);
#ifdef VERIFY
                    int mdCheck=0;
                    for(int i=0;i<n;i++)if(i!=c.z)mdCheck+=dist[i][c.b[i]];
                    if(bounded&&mdCheck!=c.md)throw logic_error("md");
                    Node copy=c;if(c.score!=initScore(copy,rank)||c.hash!=hash(c.b,c.z))throw logic_error("delta");
#endif
                    slots[slot]=int(keys.size());keys.push_back({c.score,int(keys.size()),c.hash});
                }
            }
            if(int(keys.size())>width){
                auto cmp=[](const Pick& a,const Pick& b){return a.score!=b.score?a.score<b.score:a.hash<b.hash;};
                nth_element(keys.begin(),keys.begin()+width,keys.end(),cmp);keys.resize(width);
            }
            if(hist.size()+keys.size()>16000000)return out;
            cur.clear();
            for(auto k:keys){
                cur.push_back(next[k.index]);auto& a=cur.back();
                hist.push_back({a.trace,a.prev[side],uint8_t(side)});a.trace=hist.size()-1;
            }
        }
        return out;
    }
    void polish(const Board& b,Answer& ans,Clock::time_point end,int& passes){
        mt19937 rng(131);
        for(int step=0;step<4000 && Clock::now()<end;step++){
            int len=ans.path.size();if(len<8)break;
            vector<Board> chain{b};
            vector<int> zs{blank(b)};
            for(char ch:ans.path){
                int z=zs.back(),q=adj[z][find(MOVE,MOVE+4,ch)-MOVE];
                Board t=chain.back();swap(t[z],t[q]);chain.push_back(t);zs.push_back(q);
            }
            int span=min(len,24+int(rng()%99)),best=-10000,lo=0;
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
                if(slack>best)best=slack,lo=i,rel=r;
            }
            if(rel==goal()){ans.path.erase(lo,span);continue;}
            int width=64<<(step%5);
            int first=step%2?0:1000;
            if(step%3)first=(step%2?1:-1)*(2+int(rng()%(span/2)));
            bool neutral=step%7==0;
            coef=tile=mode?int(rng()%4)*2:0;
            static constexpr int styles[]={0,4,5,1,8,9,3,2};
            int rank=styles[rng()%8];
            blend=step%5?10:7;
            active=&ensemble[policy==0?1:policy==2&&step%2?1:3];
            if(policy==4||policy==6)blend=10;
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
        Answer ans;passes=0;
        mt19937 rng(73812);

        auto end=Clock::now()+chrono::duration_cast<Clock::duration>(chrono::duration<double>(seconds));
        if(b==goal())return ans;
        int lb=max(eval(b,blank(b)).h,eval(inv(b),n-1).h);
        for(int j=0;j<100;j++){
            if(Clock::now()>=end||(!ans.path.empty()&&int(ans.path.size())==lb))break;
            int up=ans.path.empty()?1000:int(ans.path.size());
            if(!ans.path.empty()&&Clock::now()>=end-chrono::milliseconds(int(seconds*(option==16?120:option==17?520:340))))break;
            // Diverse two-ended restarts. Never repeat a capped pass verbatim.
            static constexpr int mix[]={4,4,5,5,8,8,9,9,3,3,4,4};
            int variant=mix[j%12];
            int width=j<2?96:192+j*11,first=j%2?0:1000;
            if(j>=2)first=(j%2?1:-1)*(j<20?25+3*j:4+(j*29)%71);
            static constexpr int strengths[]={4,4,5,3,4,6,2,6,4,3,6,5};
            coef=tile=mode?strengths[j%12]:0;
            static constexpr int strengths2[]={10,10,8,8,10,10,9,9,10,10,7,7};
            blend=strengths2[j%12];
            width=j<2?160:256+j*35;
            int model=policy==0?0:policy==2&&j%2?0:2;
            if(policy==3&&j%4>=2)model=3;
            if(policy==4||policy==6)blend=10;
            if(policy==5||policy==6)width=96+j*19;
            if(policy==7){width=192+j*31;first=j%2?0:1000;}
            if(bounded&&model==2&&chosen)model=4;
            active=&ensemble[model];
            int plan=option;

            bool repair=plan&&j>=(plan==2?2:plan==3?8:4)&&up<1000;
            bool neutral=plan==4||plan==5||plan==6||plan==12||plan==13;
            neutral=repair&&neutral&&(plan==4||j%3!=0);
            if(repair&&plan==7&&j%5==0)repair=false;
            int lhs=0,rhs=0;
            string head,tail;
            int z=-1;
            Board rel=b;
            if(repair){
                int cut=8+rng()%max(1,up*60/100);
                if(plan==8)cut=6+rng()%max(1,up*3/10);
                if(plan==9)cut=up/3+rng()%max(1,up/2);
                if(plan==10)cut=6+rng()%max(1,up*8/10);
                cut=min(cut,max(0,up-20));
                // Preserve one end, then search from the other end back to the cut.
                if(j%2)lhs=cut;else rhs=cut;
                head=ans.path.substr(0,lhs);tail=ans.path.substr(up-rhs);
                Board a=advance(b,head,false),p=inv(advance(goal(),tail,true));
                z=blank(a);for(int i=0;i<n;i++)rel[i]=p[a[i]];
                up-=lhs+rhs;
                first=lhs?0:1000;
                if(plan==6||plan==11)width=128+j*12;
                if(plan==12)width=320+j*68;
                if(plan==13||plan==14)width=144+(j%9)*85;
                if(plan==15)active=&ensemble[3];
            }
            auto got=beam(rel,width,first,0,up+neutral,variant,end,true,z);
            if(!got.path.empty()){
                got.path=head+got.path+tail;
                if(!replay(b,got.path))throw logic_error("crossover");

            }
            ++passes;ans.expanded+=got.expanded;
            if(!got.path.empty())ans.path=move(got.path);
        }
        if(!ans.path.empty()&&int(ans.path.size())>lb)polish(b,ans,end,passes);
        return ans;
    }
};
int main(int argc,char**argv){
    if(argc!=4)return 2;
    int w=stoi(argv[1]);double seconds=stod(argv[2]);
    if(w<6||w>7||seconds<=0)return 2;
    auto load=Clock::now();Puzzle p(w);p.tables();p.option=stoi(argv[3]);if(p.option<0||p.option>17)return 2;
    int arg=106;

    p.bounded=arg>=100;p.chosen=arg%10!=0;
    p.ensemble.resize(4+p.chosen);for(int i=0;i<int(p.ensemble.size());i++)p.load(i,arg%10);
    cerr<<"setup seconds="<<chrono::duration<double>(Clock::now()-load).count()<<" groups="<<0<<"\n";
    cout<<"case,arm,lower,length,seconds,expanded,passes,rss_kib,path\n";
    int id,arm;
    while(cin>>id>>arm){
        Board b{};int t;for(int i=0;i<p.n;i++){if(!(cin>>t)||t<0||t>=p.n)return 2;b[i]=t;}
        if(!p.valid(b)||arm<0||arm>=2)return 2;
        auto start=Clock::now();int lower=max(p.eval(b,p.blank(b)).h,p.eval(p.inv(b),p.n-1).h);
        p.mode=1;fill(p.memo.begin(),p.memo.end(),0);p.generation=0;
        p.blend=10;p.policy=arm?(w==6?3:4):0;
        int passes;auto ans=p.solve(b,arm,seconds,passes);
        double elapsed=chrono::duration<double>(Clock::now()-start).count();
        int length=ans.path.empty()&&b!=p.goal()?-1:int(ans.path.size());
        if(length>=0&&(!p.replay(b,ans.path)||length<lower))throw logic_error("invalid solve");
        rusage u{};getrusage(RUSAGE_SELF,&u);
        cout<<id<<','<<arm<<','<<lower<<','<<length<<','<<elapsed<<','<<ans.expanded<<','<<passes<<','<<u.ru_maxrss<<','<<ans.path<<endl;
    }
    return 0;
}
