from pathlib import Path
s=Path('../v5/next.cpp').read_text()
s=s.replace('Board pos{},c{},d{};', 'Board pos{},c{},d{};int md=0;')
s=s.replace('int code[MAX]', 'bool bounded=false; int code[MAX]')
s=s.replace('ifstream f((idx>=2?', '''ifstream f(idx==4?"a"+to_string(modelId)+"_"+to_string(w)+".txt":"../v5/"+(idx>=2?''')
s=s.replace('void load(int idx)', 'void load(int idx,int modelId)')
s=s.replace('root.score=initScore', '''// A relative permutation and its inverse give the same Manhattan sum.
        // Exclude the current hole even when a slice ends away from the corner.
        if(bounded){
            for(int i=0;i<n;i++)if(i!=root.z)root.md+=dist[i][b[i]];
            if(root.md>=upper)return out;
        }
        root.score=initScore''')
s=s.replace('Node c=a;swap','''int md=0;
                    if(bounded){
                        int tile=a.b[q];
                        md=a.md+dist[a.z][tile]-dist[q][tile];
                        // The cap is exclusive, including in the equal-length repair pass.
                        if(md+depth+1>=upper)continue;
                    }
                    Node c=a;c.md=md;swap''')
s=s.replace('Node copy=c;', '''int mdCheck=0;
                    for(int i=0;i<n;i++)if(i!=c.z)mdCheck+=dist[i][c.b[i]];
                    if(bounded&&mdCheck!=c.md)throw logic_error("md");
                    Node copy=c;''')
s=s.replace('active=&ensemble[model];','if(bounded&&model==2&&chosen)model=4;\n            active=&ensemble[model];')
s=s.replace('bool bounded=false;', 'bool bounded=false,chosen=false;')
s=s.replace('if(argc!=3)','if(argc!=4)').replace('p.ensemble.resize(4);for(int i=0;i<4;i++)p.load(i);','''int arg=stoi(argv[3]);
    if(arg!=0&&(arg<100||arg>107))return 2;
    p.bounded=arg>=100;p.chosen=arg%10!=0;
    p.ensemble.resize(4+p.chosen);for(int i=0;i<int(p.ensemble.size());i++)p.load(i,arg%10);''')
s=s.replace('// General sliding-puzzle dual beam pilot. C++20, CPU only.','// Sliding-puzzle v6. 0 reproduces v5 next, 100 adds a bound, 10k selects new table k.')
Path('solver.cpp').write_text(s)
