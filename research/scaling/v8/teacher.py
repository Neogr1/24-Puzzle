from pathlib import Path
s=Path('../v6/average.cpp').read_text().replace('Board','State')
s='#define main hidden_solver\n#include "../v7/v7.cpp"\n#undef main\n'+s
s=s.replace('struct Trace{','''// Roll out alternatives with the previous evaluator, excluding the reference first move.
pair<State,int> rival(Puzzle& p,const State& r,int z,int avoid,int steps,int width,mt19937& rng){
    Board input{};copy_n(r.begin(),n,input.begin());Node cur[16],next[64];
    cur[0].b=input;cur[0].z=z;cur[0].score=p.initScore(cur[0],0);
    cur[0].prev[0]=avoid;
    int size=1;
    for(int j=0;j<steps;j++){
        int k=0;
        for(int a=0;a<size;a++){
            Node& b=cur[a];
            for(int m=0;m<4;m++){
                int q=p.adj[b.z][m];if(q<0||q==b.prev[0])continue;
                Node& c=next[k++];c=b;c.prev[0]=b.z;c.z=q;swap(c.b[q],c.b[b.z]);
                c.score=p.delta(b,c,0,m);
            }
        }
        if(k>width)nth_element(next,next+width,next+k,[](const Node& a,const Node& b){return a.score<b.score;});
        size=min(width,k);copy_n(next,size,cur);
    }
    const Node& b=cur[rng()%size];State out{};copy_n(b.b.begin(),n,out.begin());return {out,b.z};
}
struct Trace{''')
s=s.replace('mt19937 rng(427+w+seed*1009);Train model;', '''mt19937 rng(427+w+seed*1009);Train model;
 Puzzle teacher(w);teacher.ensemble.resize(5);for(int i=0;i<5;i++)teacher.load(i,6);teacher.blend=10;teacher.active=&teacher.ensemble[4];
 int how=stoi(argv[4]);''')
s=s.replace('rep<750000','rep<440000').replace('rep>=250000','rep>=180000')
s=s.replace('int tries=logit&&(arm&1)?(rep%3?5:1):1;', '''bool difficult=logit&&rep%10<(how&1?8:4);
    if(difficult){
        if(how&2)k=1+rng()%min(27,d-1);
        pos=rel(s+k*dir);
        auto q=rival(teacher,neg,z,last,k,(how&4)?4:1,rng);
        neg=q.first;z=q.second;
    }else{int tries=1;''')
s=s.replace('neg=hard;z=hz;', 'neg=hard;z=hz;}')
s=s.replace('model.save("mean"+to_string(arm)+"s"+to_string(seed)+"_"+to_string(w)+".txt");','model.save("teacher"+to_string(how)+"_"+to_string(w)+".txt");')
Path('teacher.cpp').write_text(s)
