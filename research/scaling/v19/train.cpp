#define main unused_collect
#include "collect.cpp"
#undef main
#include <cmath>
#include <iomanip>
int canon[10000],hole[10000];
void tables(){
    for(int k=0;k<10000;k++){
        canon[k]=k;
        for(int r=0;r<8;r++){
            int v=0;
            for(int j=0,b=k;j<4;j++,b/=10){
                int t=b%10,x=t%3-1,y=t/3-1,u=j%2,h=j/2;
                if(t==9)hole[k]=1;
                if(r&1)swap(x,y),swap(u,h);
                if(r&2)x=-x,u=1-u;
                if(r&4)y=-y,h=1-h;
                int p[]={1,10,100,1000};
                v+=(t==9?9:4+x+3*y)*p[u+2*h];
            }
            canon[k]=min(v,canon[k]);
        }
    }
}
struct MoveFeat{
    int base,len;vector<int> idx;
    double dot(const double *w)const{
        double r=0;for(int i:idx)r+=i>0?w[i-1]:-w[-1-i];return r;
    }
};
struct State {MoveFeat m[4];int src,id;};
double w[10000],acc[10000],avg[10000];
int diff[10000],ids[96],seen[10000],seq;
vector<State> train,test;
void readData(Puzzle& p,int src,int style){
    for(int shard=0;shard<8;shard++){
        ifstream f(string(src?"/tmp/extra19-":"/tmp/roll19-")+to_string(shard),ios::binary);
        assert(f);Row r;
        while(f.read((char*)&r,sizeof r)){
            State a;a.src=src;a.id=r.id;
            Node root{r.b,r.z};int ref=p.initScore(root,0);
            int n=0;
            for(int m=0;m<4;m++){
                auto& x=a.m[m];x.len=r.len[m];if(x.len<=0)continue;
                int q=p.adj[r.z][m];
                Node b{r.b,uint8_t(q)};swap(b.b[r.z],b.b[q]);
                x.base=p.initScore(b,0)-ref;n++;
                auto add=[&](int k,int d){
                    if((style==0||style==3)&&!hole[k])return;
                    x.idx.push_back(d*(canon[k]+1));
                };
                for(int j=0;j<36;j++){
                    if(root.c[j]!=b.c[j]){add(b.c[j],1);add(root.c[j],-1);}
                    if(root.d[j]!=b.d[j]){add(b.d[j],1);add(root.d[j],-1);}
                }
            }
            if(n>=2)(r.id<352?train:test).push_back(move(a));
        }
    }
}
void assess(int src,double scale){
    long long n=0,best=0,loss=0,old=0,wins=0,defeats=0,changed=0;
    for(auto& a:test)if(a.src==src){
        int ref=-1,select=-1,shortest=10000;
        double low=1e9;
        for(int i=0;i<4;i++){
            auto& x=a.m[i];if(x.len<=0)continue;
            if(ref<0||x.base<a.m[ref].base)ref=i;
            shortest=min(shortest,x.len);
            double cost=x.base*.0001+scale*x.dot(avg);
            if(cost<low)low=cost,select=i;
        }
        int len=a.m[select].len,baseline=a.m[ref].len;
        n++;best+=len==shortest;loss+=len-shortest;old+=baseline-shortest;
        wins+=len<baseline;defeats+=len>baseline;changed+=select!=ref;
    }
    cout<<src<<" scale "<<scale<<" n "<<n<<" best "<<best<<" regret "<<loss<<" saved "<<old-loss<<" changed "<<changed<<" wins "<<wins<<" losses "<<defeats<<"\n";
}
int main(int argc,char**argv){
    tables();int style=stoi(argv[1]);Puzzle p(7);p.ensemble.resize(7);
    for(int i=3;i<=6;i++)p.load(i,6);
    p.active=&p.ensemble[5];
    for(int j:{0,1})readData(p,j,style);
    vector<int> order(train.size());iota(order.begin(),order.end(),0);
    mt19937 rng(7137);
    int count=0;long long comparisons=0;
    double temp=style==2?1.2:.65;
    for(int epoch=0;epoch<5;epoch++){
        shuffle(order.begin(),order.end(),rng);
        for(int j:order){
            auto& a=train[j];if(style==3&&!a.src)continue;
            for(int u=0;u<4;u++)for(int v=u+1;v<4;v++){
                auto& x=a.m[u];auto& y=a.m[v];
                if(x.len<=0||y.len<=0||x.len==y.len)continue;
                if(!epoch)comparisons++;
                double sign=x.len<y.len?1:-1;
                double delta=(x.base-y.base)*.0001+x.dot(w)-y.dot(w);
                double g=sign/(1+exp(-sign*temp*delta));
                if(style==4)g*=min(2.,abs(x.len-y.len)/4.);
                int n=0;seq++;
                auto add=[&](int k,int d){
                    int key=abs(k)-1;
                    if(seen[key]!=seq)seen[key]=seq,ids[n++]=key,diff[key]=0;
                    diff[key]+=k>0?d:-d;
                };
                for(int k:x.idx)add(k,1);
                for(int k:y.idx)add(k,-1);
                for(int i=0;i<n;i++){
                    int k=ids[i];if(!diff[k])continue;
                    double grad=g*diff[k]+.09*w[k];
                    acc[k]+=grad*grad;
                    w[k]-=.075*grad/sqrt(12+acc[k]);
                }
            }
        }
        if(epoch>=1){count++;for(int k=0;k<10000;k++)avg[k]+=w[k];}
    }
    cout<<"pairs "<<comparisons<<" train "<<train.size()<<" test "<<test.size()<<"\n";
    for(auto& v:avg)v/=count;
    for(int src:{0,1})for(double scale:{0.,.25,.5,1.,1.5,2.})assess(src,scale);
    ofstream out("w"+to_string(style)+".txt");
    for(int i=0;i<10000;i++)out<<lround(1000*avg[canon[i]])<<(i%100==99?'\n':' ');
}
