#include <bits/stdc++.h>
using namespace std;
using Board=array<int,49>;
int w,n,canon[10000],sym[8][49],tile[49][49],code[49][49],distm[49][49],adj[49][4],pairid[49][4][49][49];
constexpr int M=14000;
void tables(){
 for(int r=0;r<8;r++)for(int p=0;p<n;p++){
    int x=p%w,y=p/w;if(r&1)swap(x,y);if(r&2)x=w-1-x;if(r&4)y=w-1-y;
    sym[r][p]=w*y+x;
 }
 for(int i=0;i<10000;i++){
    canon[i]=i;
    for(int r=0;r<8;r++){
       int val=0;
       for(int j=0,k=i;j<4;j++,k/=10){
          int c=k%10,x=c%3-1,y=c/3-1,a=j%2,b=j/2;
          if(r&1)swap(x,y),swap(a,b);
          if(r&2)x=-x,a=1-a;
          if(r&4)y=-y,b=1-b;
          val+=(c==9?9:4+x+3*y)*int(pow(10,a+2*b));
       }
       canon[i]=min(canon[i],val);
    }
 }
 for(int i=0;i<n;i++){
    int dirs[]={-w,w,-1,1};
    for(int m=0;m<4;m++){int v=i+dirs[m];adj[i][m]=v>=0&&v<n&&abs(v/w-i/w)+abs(v%w-i%w)==1?v:-1;}
    for(int t=0;t<n;t++){
        int x=t%w-i%w,y=t/w-i/w;
        distm[i][t]=abs(x)+abs(y);
        code[i][t]=4+clamp(x,-1,1)+3*clamp(y,-1,1);
        tile[i][t]=3000;
        for(int r=0;r<8;r++)tile[i][t]=min(tile[i][t],sym[r][i]*n+sym[r][t]);
        for(int m=0;m<4;m++){
            int j=adj[i][m];if(j<0)continue;
            for(int u=0;u<n;u++){
                int dx=u%w-j%w,dy=u/w-j/w,d=m%2?1:-1;
                int a=d*(m<2?y:x),b=-d*(m<2?dy:dx),p=m<2?x:y,q=m<2?dx:dy;
                auto K=[](int a,int b,int c,int e){auto C=[](int v){return clamp(v,-2,2)+2;};return ((C(a)*5+C(b))*5+C(c))*5+C(e);};
                pairid[i][m][t][u]=min({K(a,p,b,q),K(a,-p,b,-q),K(b,q,a,p),K(b,-q,a,-p)});
            }
        }
    }
 }
}
Board inv(Board b){Board t{};for(int i=0;i<n;i++)t[b[i]]=i;return t;}
struct Train{
 double vals[M]{},feat[M]{},acc[M]{};
 vector<int> ids;
 bool hit[M]{};
 void add(int i,double x){if(!hit[i]){hit[i]=1;ids.push_back(i);}feat[i]+=x;}
 void features(const Board& b,int z,int sign){
    Board c{};
    for(int i=0;i<n;i++){
        c[i]=i==z?9:code[i][b[i]];
        if(i==z)continue;
        add(tile[i][b[i]],sign);
        for(int m:{1,3}){int q=adj[i][m];if(q>=0&&q!=z)add(2500+pairid[i][m][b[i]][b[q]],sign);}
    }
    for(int i=0;i<n-w;i++)if(i%w<w-1)add(3200+canon[c[i]+10*c[i+1]+100*c[i+w]+1000*c[i+w+1]],sign);
 }
 void both(const Board& b,int z,int sign){
    features(b,z,sign);features(inv(b),b[z],sign);
 }
 void step(double target,bool logistic,double rate){
    double diff=0;
    for(int i:ids)diff+=feat[i]*vals[i];
    double grad=logistic?1/(1+exp(-diff)):clamp((diff-target)*.15,-1.,1.);
    for(int i:ids){
        if(feat[i]){
            double g=grad*feat[i]+(i>=3200?.006:.002)*vals[i];
            acc[i]+=g*g;vals[i]-=rate*g/sqrt(1+acc[i]);
        }
        hit[i]=0;feat[i]=0;
    }
    ids.clear();
 }
 void save(string file){
    ofstream out(file);
    for(int i=0;i<n;i++){for(int t=0;t<n;t++)out<<lround(1000*vals[tile[i][t]])<<" ";out<<"\n";}
    for(int i=0;i<625;i++)out<<lround(1000*vals[2500+i])<<" ";
    out<<"\n";
    for(int i=0;i<10000;i++)out<<lround(1000*vals[3200+canon[i]])<<" ";
    out<<"\n";
 }
};
struct Trace{vector<Board> b;vector<int> z;};
int main(int argc,char**argv){
 int arm=stoi(argv[2]);
 w=stoi(argv[1]);n=w*w;tables();
 string path;Board b{};vector<Trace> corpus;
 while(cin>>b[0]){
    for(int i=1;i<n;i++)cin>>b[i];cin>>path;
    int z=find(b.begin(),b.begin()+n,n-1)-b.begin();
    Trace t{{b},{z}};
    for(char ch:path){int q=adj[z][string("UDLR").find(ch)];assert(q>=0);swap(b[z],b[q]);z=q;t.b.push_back(b);t.z.push_back(z);}
    for(int i=0;i<n;i++)assert(b[i]==i);
    if(path.size()>=16)corpus.push_back(move(t));
 }
 int seed=stoi(argv[3]);
 mt19937 rng(427+w+seed*1009);Train model;
 double totals[M]{};int count=0;
 for(int rep=0;rep<750000;rep++){
    auto& t=corpus[rng()%corpus.size()];int len=t.b.size()-1;
    int d=12+rng()%(len-11),s=rng()%(len-d+1),v=s+d,dir=1;
    if(arm&2){d=max(d,12+int(rng()%(len-11)));s=rng()%(len-d+1);v=s+d;}
    if(rng()%2)swap(s,v),dir=-1;
    int k=1+rng()%min(arm&4?38:15,d-1);
    Board p=inv(t.b[v]);auto rel=[&](int a){Board r{};for(int i=0;i<n;i++)r[i]=p[t.b[a][i]];return r;};
    Board pos=rel(s+k*dir),neg=rel(s);
    int z=t.z[s],last=t.z[s+dir];
    bool logit=rep%5>=(arm&4?3:1);
    int tries=logit&&(arm&1)?(rep%3?5:1):1;
    double best=1e50;Board hard{};int hz=0;
    for(int r=0;r<tries;r++){
    neg=rel(s);z=t.z[s];last=t.z[s+dir];
    if(logit)for(int j=0;j<k;j++){
        int all[4],down[4],a=0,h=0;
        for(int q:adj[z])if(q>=0&&q!=last){
            all[a++]=q;if(distm[neg[q]][z]<distm[neg[q]][q])down[h++]=q;
        }
        int q=h&&rng()%100<76?down[rng()%h]:all[rng()%a];swap(neg[q],neg[z]);last=z;z=q;
    }
    if(tries==1){hard=neg;hz=z;break;}
    model.both(neg,z,1);double score=0;
    for(int i:model.ids){
        score+=model.vals[i]*model.feat[i];model.feat[i]=0;model.hit[i]=false;
    }
    model.ids.clear();
    if(score<best)best=score,hard=neg,hz=z;
    }
    neg=hard;z=hz;
    model.both(pos,t.z[s+k*dir],1);model.both(neg,z,-1);
    model.step(-.75*k,logit,.23);
    if(rep>=250000 && rep%2000==1999){
        for(int i=0;i<M;i++)totals[i]+=model.vals[i];
        count++;
    }
 }
 for(int i=0;i<M;i++)model.vals[i]=totals[i]/count;
 model.save("mean"+to_string(arm)+"s"+to_string(seed)+"_"+to_string(w)+".txt");
 cerr<<w<<" trained on "<<corpus.size()<<" paths\n";
}
