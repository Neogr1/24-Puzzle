#include <bits/stdc++.h>
using namespace std;
using U=uint64_t;
constexpr int N=49*49*49*49, stride[]={1,49,2401,117649};
constexpr U ALL=(1ULL<<49)-1;
constexpr U L=ALL/127,R=L<<6;
U neighbors(U a){return (((a&~L)>>1)|((a&~R)<<1)|(a>>7)|(a<<7))&ALL;}
U flood(U a){
    U x=a&-a;
    for(;;){U next=x|(neighbors(x)&a);if(next==x)return x;x=next;}
}
U region[N];int startAt[N];
vector<U> parts;
int adj[49][4];
int entry(int k,int z){
    if((region[k]>>z)&1)return k;
    int j=startAt[k];while(!((parts[j]>>z)&1))j++;
    return N+j;
}
using A=array<int,4>;
A decode(int k){return {k%49,k/49%49,k/2401%49,k/117649};}
int main(int argc,char**argv){
    auto t=chrono::steady_clock::now();
    for(int i=0;i<49;i++){
        int m=0;for(U a=neighbors(1ULL<<i);a;a&=a-1)adj[i][m++]=__builtin_ctzll(a);
        while(m<4)adj[i][m++]=-1;
    }
    int valid=0;
    for(int k=0;k<N;k++){
        U a=ALL;for(int x:decode(k))a&=~(1ULL<<x);
        if(__builtin_popcountll(a)!=45)continue;
        valid++;
        a^=(region[k]=flood(a));
        if(a)startAt[k]=parts.size();
        while(a){U b=flood(a);parts.push_back(b);a^=b;}
    }
    cerr<<"placements "<<valid<<" extra components "<<parts.size()<<endl;
    auto make=[&](int i){
        // Six square orbits, eight horizontal-line orbits.
        static int corner[]={0,1,2,8,9,16};
        int g=i<6?corner[i]:(i-6)/2*7+(i-6)%2;
        A dest=i<6?A{g,g+1,g+7,g+8}:A{g,g+1,g+2,g+3};
        int home=0;for(int l=0;l<4;l++)home+=stride[l]*dest[l];
        vector<unsigned char>d(N+parts.size(),255);
        vector<int>queue;queue.reserve(valid+parts.size());
        queue.push_back(home+N*__builtin_ctzll(region[home]));d[home]=0;
        for(size_t j=0;j<queue.size();j++){
            int code=queue[j],k=code%N;auto p=decode(k);
            int id=entry(k,code/N);
            U free=id<N?region[k]:parts[id-N];
            int next=d[id]+1;
            for(int r=0;r<4;r++){
                int x=p[r];
                for(int q:adj[x]){
                    if(q<0)break;
                    if(!(free>>q&1))continue;
                    int target=k+(q-x)*stride[r];
                    int u=entry(target,x);
                    if(d[u]!=255)continue;
                    d[u]=next;queue.push_back(target+N*x);
                }
            }
        }
        assert(queue.size()==valid+parts.size());
        long mass=0,positive=0;int maxGap=0;
        for(int k=0;k<N;k++){
            if(!region[k]){d[k]=0;continue;}
            auto p=decode(k);int md=0;U rest=ALL^region[k];
            for(int r=0;r<4;r++){int x=p[r],y=dest[r];md+=abs(x/7-y/7)+abs(x%7-y%7);rest&=~(1ULL<<x);}
            if(rest)for(int m=startAt[k];rest;m++){d[k]=min(d[k],d[N+m]);rest^=parts[m];}
            int gap=int(d[k])-md;assert(gap>=0&&gap%2==0);
            d[k]=gap;mass+=gap;positive+=gap>0;maxGap=max(gap,maxGap);
        }
        ofstream f("pdb/"+to_string(i)+".bin",ios::binary);
        f.write((char*)d.data(),N);if(!f)abort();
        ostringstream out;out<<i<<" "<<positive<<" "<<maxGap<<" "<<mass<<"\n";cerr<<out.str();
    };
    int count=argc>1?stoi(argv[1]):14;
    #pragma omp parallel for schedule(dynamic)
    for(int i=0;i<count;i++)make(i);
    cerr<<"seconds "<<chrono::duration<double>(chrono::steady_clock::now()-t).count()<<endl;
}
