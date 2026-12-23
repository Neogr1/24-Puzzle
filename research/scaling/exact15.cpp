// Independent exhaustive IDA* reference using the existing 15-Puzzle 6-6-3 PDBs.
// Input files are verified/decompressed by exact15.py. C++20.
#include <bits/stdc++.h>
using namespace std;
using Clock=chrono::steady_clock;
struct Exact{
  int A[16][4], trans[16], g[16], shift[16];
  vector<uint8_t> db[3];
  array<int,16>b{};
  string path;
  uint64_t nodes=0;
  bool timed=false;
  Clock::time_point end;
  Exact(const string& dir){
    const vector<int> groups[]={{0,1,2,3,4,5},{8,9,10,12,13,14},{6,7,11}};
    for(int i=0;i<16;i++){
      trans[i]=i%4*4+i/4;
      A[i][0]=i>=4?i-4:-1; A[i][1]=i<12?i+4:-1;
      A[i][2]=i%4?i-1:-1; A[i][3]=i%4!=3?i+1:-1;
    }
    for(int k=0;k<3;k++){
      auto& t=groups[k];int size=1<<(4*t.size());db[k].resize(size,255);
      string f=dir+"/"+to_string(k)+".raw";ifstream in(f,ios::binary);
      function<void(int,int,int)> fill=[&](int d,int used,int packed){
        if(d==int(t.size())){int v=in.get();if(v<0)throw runtime_error("short PDB");db[k][packed]=v;return;}
        for(int p=0;p<16;p++)if(!(used>>p&1))fill(d+1,used|(1<<p),(packed<<4)|p);
      };fill(0,0,0);if(in.get()!=EOF)throw runtime_error("long PDB");
      for(int j=0;j<int(t.size());j++)g[t[j]]=k,shift[t[j]]=4*(int(t.size())-1-j);
    }
  }
  using Id=array<int,6>;
  int h(const Id& id)const{return max(db[0][id[0]]+db[1][id[1]]+db[2][id[2]],db[0][id[3]]+db[1][id[4]]+db[2][id[5]]);}
  bool dfs(int z,int prev,int left,Id id){
    if((++nodes&65535)==0&&Clock::now()>=end){timed=true;return false;}
    int v=h(id);if(v>left)return false;if(v==0){for(int i=0;i<16;i++)if(b[i]!=i)throw runtime_error("zero PDB");return true;}
    for(int m=0;m<4;m++){
      int q=A[z][m];if(q<0||m==(prev^1))continue;
      int t=b[q],u=trans[t];Id next=id;
      next[g[t]]+=(z-q)*(1<<shift[t]);next[3+g[u]]+=(trans[z]-trans[q])*(1<<shift[u]);
      swap(b[q],b[z]);path.push_back("UDLR"[m]);
      bool ok=dfs(q,m,left-1,next);swap(b[q],b[z]);if(ok)return true;path.pop_back();if(timed)return false;
    }
    return false;
  }
  bool solve(double secs,int& bound){
    Id id{};int z=-1;
    for(int i=0;i<16;i++){int t=b[i];if(t==15){z=i;continue;}int u=trans[t];id[g[t]]|=i<<shift[t];id[3+g[u]]|=trans[i]<<shift[u];}
    path.clear();nodes=0;timed=false;end=Clock::now()+chrono::duration_cast<Clock::duration>(chrono::duration<double>(secs));
    // PDB sums preserve the Manhattan parity, each real move changes it by one.
    for(bound=h(id);bound<=80;bound+=2){if(dfs(z,255,bound,id))return true;if(timed)break;}return false;
  }
};
int main(int argc,char**argv){
 if(argc!=3)return 2;Exact s(argv[1]);double secs=stod(argv[2]);int i;
 cout<<"case,optimal,seconds,nodes,last_bound,path\n";
 while(cin>>i){
  for(int& t:s.b)cin>>t;
  auto start=Clock::now();int bound;bool ok=s.solve(secs,bound);
  cout<<i<<','<<(ok?int(s.path.size()):-1)<<','<<chrono::duration<double>(Clock::now()-start).count()<<','<<s.nodes<<','<<bound<<','<<(ok?s.path:"")<<endl;
 }
}
