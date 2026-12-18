// Arbitrary-endpoint bridge via bounded DFS with exact-state dominance.
#include <bits/stdc++.h>
using namespace std;
using Board=string;
const string labels="LRUD";
const int delta[]={-1,1,-5,5};
int move_to(int z,int m){
    if((m==0&&z%5==0)||(m==1&&z%5==4))return -1;
    int p=z+delta[m];return p<0||p>=25?-1:p;
}
Board step(Board b,char c){
    int z=b.find(char(24)),m=labels.find(c);
    if(m<0||m>=4||move_to(z,m)<0)throw runtime_error("step");
    swap(b[z],b[move_to(z,m)]);return b;
}
struct Search {
    struct Entry {char key[25];uint8_t rem;unsigned stamp;};
    vector<Entry> table=vector<Entry>(1<<18);
    unsigned stamp=0;
    int md[25][25],order[4]={0,1,2,3};
    long long nodes,limit;
    string path;
    bool cutoff;
    bool dfs(Board& b,int z,int prev,int h,int rem){
        if(!h)return true;
        if(nodes>=limit){cutoff=true;return false;}
        size_t idx=hash<string>{}(b)&(table.size()-1);
        auto& e=table[idx];
        if(e.stamp==stamp && e.rem>=rem && !memcmp(e.key,b.data(),25))return false;
        memcpy(e.key,b.data(),25);e.rem=rem;e.stamp=stamp;++nodes;
        for(int m:order){
            int p=move_to(z,m);if(p<0||m==(prev^1))continue;
            int t=b[p],v=h-md[t][p]+md[t][z];
            if(v>rem-1)continue;
            swap(b[z],b[p]);path+=labels[m];
            if(dfs(b,p,m,v,rem-1))return true;
            path.pop_back();swap(b[z],b[p]);
            if(cutoff)break;
        }
        return false;
    }
    bool run(Board a,const Board& b,int bound,long long cap){
        ++stamp;nodes=0;cutoff=false;limit=cap;path.clear();
        for(int i=0;i<25;i++)for(int j=0;j<25;j++)
            md[int(b[i])][j]=abs(i/5-j/5)+abs(i%5-j%5);
        int h=0;
        for(int j=0;j<25;++j)if(a[j]!=24)h+=md[int(a[j])][j];
        return h<=bound&&dfs(a,a.find(char(24)),-1,h,bound);
    }
};
struct Route{
    string path;vector<Board> states;
    Route(Board b,string s):path(s),states{b}{
        for(char c:s)states.push_back(step(states.back(),c));
        for(int i=0;i<25;i++)if(states.back()[i]!=i)throw runtime_error("invalid path");
    }
};
int main(int argc,char**argv){
    if(argc!=4&&argc!=5)return 1;
    bool rev=argc==5&&string(argv[4])=="reverse";
    int k=stoi(argv[1]),gen=stoi(argv[3]);long long cap=stoll(argv[2]);
    if(k<2||k>64||cap<=0||gen<0||gen>1000)return 1;
    Search q;
    if(argc==5&&!rev){
        string perm=argv[4],copy=perm;
        sort(copy.begin(),copy.end());
        if(copy!="DLRU")return 6;
        for(int j=0;j<4;j++)q.order[j]=labels.find(perm[j]);
    }
    int id,d,t;string x,y;double sec;
    cout<<"case,ref,U,k,policy,source_seconds,edits,windows,nodes,cuts,seconds,success,offset,bridge,solution,alternative\n";
    while(cin>>id>>d>>x>>y>>sec){
        Board b;for(int i=0;i<25;++i){if(!(cin>>t))return 2;b+=char(t);}
        int u=x.size();if(k>u) return 3;
        Route a(b,x);
        using Clock=chrono::steady_clock;
        auto test=[&](const Route& l,const Route& r,string tag,double cost,int edits){
            auto start=Clock::now();long long nodes=0;int cuts=0,n=0,index=-1;
            string answer,bridge;
            for(int i=0;i<=u-k;i++){
                int j=i+k+int(r.path.size())-u;
                ++n;
                bool ok=rev?q.run(r.states.at(j),l.states.at(i),k-2,cap)
                           :q.run(l.states.at(i),r.states.at(j),k-2,cap);
                if(ok&&rev){
                    reverse(q.path.begin(),q.path.end());
                    for(char& c:q.path)c=labels[labels.find(c)^1];
                }
                nodes+=q.nodes;cuts+=q.cutoff;
                if(ok&&index<0){
                    index=i;bridge=q.path;
                    answer=l.path.substr(0,i)+bridge+r.path.substr(j);
                    Route check(b,answer);
                    if(int(answer.size())>u-2||int(answer.size())<d)return false;
                }
            }
            double elapsed=chrono::duration<double>(Clock::now()-start).count();
            cout<<id<<','<<d<<','<<u<<','<<k<<','<<tag<<','<<cost<<','<<edits<<','<<n<<','<<nodes<<','<<cuts<<','<<elapsed<<','<<(index>=0)<<','<<index<<','<<bridge<<','<<answer<<','<<(l.path==x?r.path:l.path)<<endl;
            return true;
        };
        if(!gen&&!test(a,a,"AA",0,0))return 4;
        int edits=0;
        if(gen){
            mt19937 rng(241219+id);
            auto start=Clock::now();Route cur=a;
            for(int j=0;j<gen;j++){
                int len=min(32,int(cur.path.size()));
                int i=rng()%(cur.path.size()-len+1);
                shuffle(q.order,q.order+4,rng);
                if(!q.run(cur.states[i],cur.states[i+len],len,100000))continue;
                string s=cur.path.substr(0,i)+q.path+cur.path.substr(i+len);
                if(s!=cur.path){cur=Route(b,s);edits++;}
                if(int(s.size())<u)break;
            }
            y=cur.path;sec=chrono::duration<double>(Clock::now()-start).count();
            iota(q.order,q.order+4,0);
            cout<<id<<','<<d<<','<<u<<','<<k<<",gen,"<<sec<<','<<edits<<",0,0,0,0,"<<(int(y.size())<u)<<",-1,,"<<(int(y.size())<u?y:"")<<','<<y<<endl;
        }
        if(x==y||y.size()<x.size())continue;
        Route alt(b,y);
        if(!test(a,alt,"AB",sec,edits)||!test(alt,a,"BA",sec,edits)||!test(alt,alt,"BB",sec,edits))return 5;
    }
}
