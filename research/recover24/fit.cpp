#include "../neighbors/edge.hpp"
#include <cmath>
#include <numeric>
#include <random>
#include <iostream>
using namespace p24;
struct Pair{Board x,y;uint8_t z,q;int a,b;};
static_assert(sizeof(Pair)==60);
constexpr int K=37667;
int canon[K],edge[25][25],count[K],seen[K],keys[300],step=0,num;
double w[K],avg[K],acc[K];
int coord(int p,int n,int r){
    if(p==25)return p;
    int x=p%n,y=p/n;
    if(r&1)std::swap(x,y);
    if(r&2)x=n-1-x;
    if(r&4)y=n-1-y;
    return y*n+x;
}
void init(){
    int k=0;
    for(int i=0;i<25;i++)for(int j:{i+1,i+5})if(j<25&&md(i,j)==1)edge[i][j]=edge[j][i]=k++;
    std::iota(canon,canon+K,0);
    for(int r=0;r<8;r++){
        auto c=[&](int p){return coord(p,5,r);};
        for(int i=0;i<25;i++)for(int t=0;t<25;t++){
            int a=2+i*25+t;
            canon[a]=std::min(canon[a],2+25*c(i)+c(t));
        }
        for(int a=0;a<10000;a++){
            int y=0,p[]={1,10,100,1000};
            for(int i=0,b=a;i<4;i++,b/=10)y+=p[coord(i,2,r)]*(b%10==9?9:coord(b%10,3,r));
            canon[627+a]=std::min(canon[627+a],627+y);
        }
        for(int i=0;i<25;i++)for(int j:{i+1,i+5})if(j<25&&md(i,j)==1)
        for(int x=0;x<=25;x++)for(int y=0;y<=25;y++){
            int a=10627+676*edge[i][j]+26*x+y;
            int b=10627+676*edge[c(i)][c(j)]+(c(i)<c(j)?26*c(x)+c(y):26*c(y)+c(x));
            canon[a]=std::min(canon[a],b);
        }
    }
}
void add(int i,int v){
    int k=canon[i];if(seen[k]!=step){seen[k]=step;keys[num++]=k;count[k]=0;}
    count[k]+=v;
}
void encode(Board b,int z,int sign){
    Board d{};int f[25],g[25];
    for(int i=0;i<25;i++){
        int t=b[i];d[t]=i;
        if(i==z){f[i]=g[t]=9;continue;}
        add(2+25*i+t,sign);
        f[i]=4+std::clamp(t%5-i%5,-1,1)+3*std::clamp(t/5-i/5,-1,1);
        g[t]=8-f[i];
    }
    d[b[z]]=b[z]=25;
    for(int i=0;i<25;i++){
        if(i%5<4&&i<20)for(auto a:{f,g})add(627+a[i]+10*a[i+1]+100*a[i+5]+1000*a[i+6],sign);
        for(int j:{i+1,i+5})if(j<25&&md(i,j)==1){
            int off=10627+676*edge[i][j];add(off+26*b[i]+b[j],sign);add(off+26*d[i]+d[j],sign);
        }
    }
}
int main(){
    init();std::vector<Pair> pairs;
    for(int j=0;j<8;j++){
        std::ifstream f("mine_"+std::to_string(j)+".bin",std::ios::binary);
        if(!f)return 2;
        Pair p;while(f.read((char*)&p,sizeof p))pairs.push_back(p);
    }
    if(pairs.empty())return 3;
    std::cout<<pairs.size()<<" pairs\n";
    std::mt19937 rng(281409);
    for(int i=0;i<5;i++){
        std::shuffle(pairs.begin(),pairs.end(),rng);
        for(auto& p:pairs){
            step++;num=0;encode(p.x,p.z,1);encode(p.y,p.q,-1);
            double delta=(p.a-p.b)/3200.;
            for(int j=0;j<num;j++){int k=keys[j];delta+=w[k]*count[k];}
            double grad=1./(1.+exp(-delta));
            for(int j=0;j<num;j++){
                int k=keys[j];if(!count[k])continue;
                double g=grad*count[k]+.22*w[k];
                acc[k]+=g*g;w[k]-=.04*g/sqrt(12+acc[k]);
            }
        }
        if(i)for(int k=0;k<K;k++)avg[k]+=.25*w[k];
    }
    std::ifstream h("research/neighbors/edges.txt"),e("research/neighbors/easy.txt");
    int raw[K];
    for(int& v:raw){int a,b;if(!(h>>a&&e>>b))return 4;v=a+b;}
    double scales[]={.25,.5,1,1.5,-.5,0,0,0};
    for(int j=0;j<8;j++){
        std::ofstream out("fit"+std::to_string(j+1)+".txt");
        for(int k=0;k<K;k++){
            double v=raw[k]+3200*scales[j]*avg[canon[k]];
            if(k<2&&j>=5)v*=j==5?.5:j==6?1.5:0.;
            out<<lround(v)<<(k%25==24||k==K-1?'\n':' ');
        }
    }
}
