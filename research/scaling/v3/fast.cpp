// General sliding-puzzle dual beam pilot. C++20, CPU only.
#include <algorithm>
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
struct Node{Board b;uint8_t z,prev[2];uint32_t trace;uint64_t hash;int score;};
struct Group{
    array<int,3> t;vector<uint8_t> d;
};
struct Puzzle{
    int w,n;
    int adj[MAX][4],dist[MAX][MAX],trans[MAX];
    uint64_t zob[MAX][MAX];
    int cost[8][MAX][MAX];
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
            for(int r=0;r<8;r++){
                int penalty[]={0,35,60,0,0,0,45,55};
                cost[r][i][t]=100*d-penalty[r]*(d>0)-(r==6?45:r==7?65:0)*diag+(r==7?5*d*d:0);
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
    int priority(const Board& b,int z,int variant) const {
        int diag=0,sq=0,edge=0; int hole=b[z],radial=0,active=0,near=20,md=0,lc=0;
        for(int i=0;i<n;i++)if(i!=z&&b[i]!=i){
            int t=b[i],d=dist[i][t];
            md+=d;
            diag+=i/w!=t/w && i%w!=t%w;
            sq+=d*d;
            edge+=(i/w==0||i/w==w-1)+(i%w==0||i%w==w-1);
            radial+=dist[t][hole];
            active++;
            near=min(near,dist[i][z]);
        }
        for(int i=0;i<w;i++){
            int a[7],c[7],na=0,nc=0;
            for(int j=0;j<w;j++){
                int x=i*w+j,t=b[x];if(x!=z&&t/w==i)a[na++]=t%w;
                x=j*w+i;t=b[x];if(x!=z&&t%w==i)c[nc++]=t/w;
            }
            lc+=lis(a,na)+lis(c,nc);
        }
        int base=100*md+180*lc;
        int co=0;
        for(int i=0;i<n;i++)if(i!=z){
            if(i%w!=w-1&&i+1!=z)co+=dist[b[i]][b[i+1]]-1;
            if(i+w<n&&i+w!=z)co+=dist[b[i]][b[i+w]]-1;
        }
        switch(variant){
          case 6:return base+4*co-45*active-45*diag;
          case 7:return base+4*co-55*active-65*diag+5*sq;
          case 8:return base+3*co-35*active-35*diag+10*sq+25*edge;
          case 9:return base+4*co-70*active+8*sq;
          case 10:return base+2*co-60*active-55*diag+35*edge;
          case 11:return base+3*co-40*active-60*diag+5*sq+20*edge;
          case 0:return base+3*co;
          case 1:return base+4*co-35*active;
          case 2:return base+4*co-60*active;
          case 3:return base+3*co-6*radial;
          case 4:return base+3*co+60*near-30*active;
          default:return base+6*co-20*active;
        }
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
        int co=0;
        for(int p:adj[q])if(p>=0&&p!=z)co-=dist[t][a.b[p]]-1;
        for(int p:adj[z])if(p>=0&&p!=q)co+=dist[t][c.b[p]]-1;
        return a.score+180*change+(rank==0?3:4)*co+cost[rank][z][t]-cost[rank][q][t];
    }
    struct Answer{string path;uint64_t expanded=0;};
    Answer beam(const Board& b,int width,int first,int period,int upper,int rank,Clock::time_point end,bool tabu=false,int startZ=-1) const{
        Answer out;
        auto target=goal();
        if(b==target)return out;
        Node root{b,uint8_t(startZ<0?blank(b):startZ),{255,255},UINT32_MAX,0,0};
        root.score=priority(b,root.z,rank);root.hash=hash(b,root.z);
        vector<Node> cur{root},next;next.reserve(width*4);cur.reserve(width*4);
        vector<Link> hist;
        int size=1;while(size<width*8)size*=2;vector<int> slots(size);
        int side=0; vector<uint64_t> visited(1<<18,0);

        const uint64_t mask=0xdb4f0b9175ae2165ULL;
        for(int depth=0;depth<upper-1&&!cur.empty();depth++){
            bool flip=first<0?(depth==0||depth==-first):(depth==first||(period&&depth>first&&(depth-first)%period==0));
            if(flip)side^=1;
            next.clear();fill(slots.begin(),slots.end(),-1);
            for(auto& a:cur){
                if((out.expanded&63)==0&&Clock::now()>=end)return out;
                if(flip){int z=a.b[a.z];a.b=inv(a.b);a.z=z;a.score=priority(a.b,z,rank);a.hash=hash(a.b,z);}
                ++out.expanded;
                if(tabu){auto key=a.hash^(side?mask:0);visited[key&(visited.size()-1)]=key;}
                for(int m=0;m<4;m++){
                    int q=adj[a.z][m];if(q<0||m==(a.prev[side]^1))continue;
                    Node c=a;swap(c.b[c.z],c.b[q]);c.z=q;c.prev[side]=m;
                    if(c.b==target){out.path=path(hist,{a.trace,uint8_t(m),uint8_t(side)});
                        if((startZ<0&&!replay(b,out.path))||int(out.path.size())!=depth+1)throw logic_error("replay");return out;}
                    int z=a.z,t=a.b[q],h=a.b[z];
                    c.hash=a.hash^zob[z][z]^zob[q][q]^zob[z][h]^zob[q][t]^zob[z][t]^zob[q][h];
                    auto key=c.hash^(side?mask:0);if(tabu&&visited[key&(visited.size()-1)]==key)continue;
                    int slot=c.hash&(size-1);
                    while(slots[slot]!=-1&&(next[slots[slot]].b!=c.b||next[slots[slot]].z!=c.z))slot=(slot+1)&(size-1);
                    if(slots[slot]!=-1)continue;
                    c.score=update(a,c,rank);
#ifdef VERIFY
                    if(c.score!=priority(c.b,c.z,rank)||c.hash!=hash(c.b,c.z))throw logic_error("delta");
#endif
                    slots[slot]=int(next.size());next.push_back(c);
                }
            }
            if(int(next.size())>width){
                auto cmp=[](const Node& a,const Node& b){return a.score!=b.score?a.score<b.score:a.hash<b.hash;};
                nth_element(next.begin(),next.begin()+width,next.end(),cmp);next.resize(width);
            }
            if(hist.size()+next.size()>16000000) return out;
            for(auto& a:next){hist.push_back({a.trace,a.prev[side],uint8_t(side)});a.trace=hist.size()-1;}
            cur.swap(next);
        }
        return out;
    }
    void polish(const Board& b,Answer& ans,Clock::time_point end,int& passes)const{
        mt19937 rng(131);
        for(int step=0;step<500 && Clock::now()<end;step++){
            int len=ans.path.size();if(len<8)break;
            vector<Board> chain{b};
            vector<int> zs{blank(b)};
            for(char ch:ans.path){
                int z=zs.back(),q=adj[z][find(MOVE,MOVE+4,ch)-MOVE];
                Board t=chain.back();swap(t[z],t[q]);chain.push_back(t);zs.push_back(q);
            }
            int span=min(len,32+int(rng()%83)),best=-10000,lo=0;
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
            int width=64<<(step%4);
            auto part=beam(rel,width,step%2?0:1000,0,span,step%3?0:1,end,true,zs[lo]);
            ++passes;ans.expanded+=part.expanded;
            if(!part.path.empty()){
                ans.path.replace(lo,span,part.path);
                if(!replay(b,ans.path))throw logic_error("window");
            }
        }
    }
    Answer solve(const Board& b,int arm,double seconds,int& passes)const{
        Answer ans;passes=0;
        auto end=Clock::now()+chrono::duration_cast<Clock::duration>(chrono::duration<double>(seconds));
        if(b==goal())return ans;
        int lb=max(eval(b,blank(b)).h,eval(inv(b),n-1).h);
        for(int j=0;j<32;j++){
            if(Clock::now()>=end||(!ans.path.empty()&&int(ans.path.size())==lb))break;
            int up=ans.path.empty()?1000:int(ans.path.size());
            if(!ans.path.empty()&&Clock::now()>=end-chrono::milliseconds(int(seconds*480)))break;
            int width=96<<min(j/2,4);
            const int mix[]={7,7,2,2,6,6,1,1,7,7,2,2};
            int variant=arm==0?(j%4<2?2:1):mix[j%12];
            auto got=beam(b,width,j%2?0:1000,0,up,variant,end,true);
            ++passes;ans.expanded+=got.expanded;
            if(!got.path.empty())ans.path=move(got.path);
        }
        if(!ans.path.empty())polish(b,ans,end,passes);
        return ans;
    }
};
int main(int argc,char**argv){
    if(argc!=3)return 2;
    int w=stoi(argv[1]);double seconds=stod(argv[2]);
    if(w<3||w>7||seconds<=0)return 2;
    auto load=Clock::now();Puzzle p(w);
    cerr<<"setup seconds="<<chrono::duration<double>(Clock::now()-load).count()<<" groups="<<0<<"\n";
    cout<<"case,arm,lower,length,seconds,expanded,passes,rss_kib,path\n";
    int id,arm;
    while(cin>>id>>arm){
        Board b{};int t;for(int i=0;i<p.n;i++){if(!(cin>>t)||t<0||t>=p.n)return 2;b[i]=t;}
        if(!p.valid(b)||arm<0||arm>1)return 2;
        auto start=Clock::now();int lower=max(p.eval(b,p.blank(b)).h,p.eval(p.inv(b),p.n-1).h);
        int passes;auto ans=p.solve(b,arm,seconds,passes);
        double elapsed=chrono::duration<double>(Clock::now()-start).count();
        int length=ans.path.empty()&&b!=p.goal()?-1:int(ans.path.size());
        if(length>=0&&(!p.replay(b,ans.path)||length<lower))throw logic_error("invalid solve");
        rusage u{};getrusage(RUSAGE_SELF,&u);
        cout<<id<<','<<arm<<','<<lower<<','<<length<<','<<elapsed<<','<<ans.expanded<<','<<passes<<','<<u.ru_maxrss<<','<<ans.path<<endl;
    }
}
