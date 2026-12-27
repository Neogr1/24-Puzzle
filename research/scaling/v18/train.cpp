#define TRAIN
#include "mine.cpp"
#undef main
constexpr int N=26*26*26*26;
int canon[N],coarse[N],style;
double wt[N],accum[N],avg[N];
int cnt[N],feature[N],seen[N],ids[144],num;
void tables(){
    for(int i=0;i<N;i++){
        int best=N,raw=0;
        for(int r=0;r<8;r++){
            int val=0;
            for(int a=0,v=i;a<4;a++,v/=26){
                int t=v%26,x=t%5-2,y=t/5-2,u=a%2,h=a/2;
                if(!r)raw+=(t==25?9:4+clamp(x,-1,1)+3*clamp(y,-1,1))*int(pow(10,a));
                if(r&1)swap(x,y),swap(u,h);
                if(r&2)x=-x,u=1-u;
                if(r&4)y=-y,h=1-h;
                int code=t==25?25:12+x+5*y;
                int place[]={1,26,676,17576};
                val+=code*place[u+2*h];
            }
            best=min(best,val);
        }
        canon[i]=best;coarse[i]=raw;
    }
}
int current=0;
void add(Puzzle& p,const Board& b,int z,int sign){
    int a[49];for(int i=0;i<49;i++)a[i]=i==z?25:p.unit[i][b[i]];
    for(int i=0;i<42;i++)if(i%7!=6){
        int idx=a[i]+26*a[i+1]+676*a[i+7]+17576*a[i+8];
        int k=canon[idx];
        if(seen[k]!=current)seen[k]=current,ids[num++]=k,feature[k]=0;
        feature[k]+=sign;
    }
}
double feats(Puzzle& p,const Board& b,int z,int sign){
    Node a{b,uint8_t(z)};int val=p.initScore(a,0);
    add(p,b,z,sign);add(p,a.pos,b[z],sign);
    return val*.0001;
}
int main(int argc,char**argv){
    int seed=stoi(argv[1]);style=stoi(argv[2]);tables();
    Puzzle p(7);p.ensemble.resize(7);for(int i=3;i<=6;i++)p.load(i,6);
    p.active=&p.ensemble[5];int snaps=0;
    for(int turn=0;turn<=8;turn++){
        bool test=turn==8;
        int file=test?8:(turn+seed)%8;
        ifstream in("/tmp/mine18-"+to_string(file),ios::binary);
        if(!in)throw runtime_error("pairs");
        Pair e;double total=0,hit[7]{},loss[7]{};
        while(in.read((char*)&e,sizeof(e))){
            if(test&&e.reward)continue;
            current++;num=0;
            double base=feats(p,e.a,e.x,1)-feats(p,e.b,e.y,-1);
            double diff=0;
            for(int j=0;j<num;j++){
                int k=ids[j];diff+=feature[k]*(test?avg[k]/snaps:wt[k]);
            }
            if(test){
                total++;
                double scales[]={0,.25,.5,.75,1,1.5,2};
                for(int j=0;j<7;j++){
                    double r=base+scales[j]*diff;
                    hit[j]+=r<0?1:r==0?.5:0;
                    loss[j]+=log1p(exp(r));
                }
            }else{
                double g=e.reward?clamp((base+diff-e.reward*.001)*.2,-1.,1.):1./(1.+exp(-(base+diff)*(style==2?2.:1.)));
                for(int j=0;j<num;j++){
                    int k=ids[j];if(!feature[k])continue;
                    double grad=g*feature[k]+(style==1?.08:.02)*wt[k];
                    accum[k]+=grad*grad;cnt[k]++;
                    wt[k]-=.075*grad/sqrt(4+accum[k]);
                }
                if(turn>=3&&current%25000==0){
                    snaps++;
                    for(int k=0;k<N;k++)avg[k]+=wt[k];
                }
            }
        }
        if(test){
            cout<<style<<" "<<total<<" samples "<<snaps<<" snapshots\n";
            for(int j=0;j<7;j++)cout<<j<<" "<<hit[j]/total<<" "<<loss[j]/total<<"\n";
        }
    }
    ofstream out("res"+to_string(style)+".txt");
    for(int i=0;i<N;i++)if(canon[i]==i&&cnt[i])out<<i<<" "<<lround(avg[i]*1000/snaps)<<" "<<cnt[i]<<"\n";
}
