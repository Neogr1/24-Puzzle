from pathlib import Path
s=Path('plans.cpp').read_text()
a=s.index('    int square[10000]');b=s.index('    int squares[MAX]',a)
s=s[:a]+'''    struct Weights{
        int square[10000],single[MAX][MAX];
        int16_t pairCost[MAX][4][MAX][MAX]{};
    };
    vector<Weights> ensemble;
    const Weights* active=nullptr;
    int code[MAX][MAX],policy=0;
'''+s[b:]
s=s.replace('void load(){','void load(int idx){\n        auto& [square,single,pairCost]=ensemble[idx];')
s=s.replace('ifstream f("lut"+to_string(w)+".txt");','ifstream f((idx?"phase"+to_string(idx)+"_":string("lut"))+to_string(w)+".txt");')
s=s.replace('for(int k=0;k<n-w;k++)if(k%w!=w-1){','if(!idx)for(int k=0;k<n-w;k++)if(k%w!=w-1){')
a=s.index('    int sq(');b=s.index('    struct Answer',a)
s=s[:a]+s[a:b].replace('single[','active->single[').replace('pairCost[','active->pairCost[').replace('square[','active->square[')+s[b:]
s=s.replace('p.load();','p.ensemble.resize(4);for(int i=0;i<4;i++)p.load(i);')
s=s.replace('            auto got=beam','''            static const int series[]={0,0,2,2,3,3,1,1,2,2,0,0};
            int choice=policy<4?policy:policy==4?series[j%12]:policy==5?2:policy==6?0:policy==7?3:j%2*2;
            active=&ensemble[choice];
            auto got=beam''')
s=s.replace('            auto part=beam','''            active=&ensemble[policy<4?policy:policy==4?step%4:1];
            auto part=beam''')
s=s.replace('p.plan=arm;', 'p.plan=1;p.policy=arm;')
Path('ensemble.cpp').write_text(s)
