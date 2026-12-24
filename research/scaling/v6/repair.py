from pathlib import Path
s=Path('base.cpp').read_text()
s=s.replace('int noise=0;uint32_t trace;', 'int noise=0;uint32_t trace;').replace('Board pos{},c{},d{};','Board pos{},c{},d{};int md=0;')
s=s.replace('int experiment=0,noise=0;', 'int experiment=0,noise=0,repair=0;')
s=s.replace('root.score=initScore', '''if(repair)for(int i=0;i<n;i++)if(i!=root.z)root.md+=dist[i][b[i]];
        if(repair&&root.md>=upper)return out;
        root.score=initScore''')
s=s.replace('Node c=a;swap', '''int md=0;
                    if(repair){
                        md=a.md+dist[a.z][a.b[q]]-dist[q][a.b[q]];
                        if(md+depth+1>=upper)continue;
                    }
                    Node c=a;c.md=md;swap''')
s=s.replace('noise=0;mt19937 rng(131);','''noise=0;mt19937 rng(131);
        unordered_set<uint64_t> used;
        active=&ensemble[3];blend=10;
        Node solved{goal(),uint8_t(n-1)};
        int zero=initScore(solved,0);''')
s=s.replace('for(int sample=0;sample<12;sample++){','''int method=repair%10;
            if(method==2||method==4||method==5)span=min(len,20+int(rng()%64));
            uint64_t picked=0;
            for(int sample=0;sample<(method>=3?36:12);sample++){''')
s=s.replace('int slack=span-md+int(rng()%12);','''int slack=span-md+int(rng()%12);
                if(method>=3){
                    if(md>=span)continue;
                    uint64_t h=hash(r,zs[i]);
                    if(used.count(h))continue;
                    Node test{r,uint8_t(zs[i])};
                    active=&ensemble[3];blend=10;
                    int pred=initScore(test,0)-zero;
                    // Compare intervals of equal size. A small predicted cost is promising.
                    slack=-(pred/1000) + int(rng()%35);
                    if(method==5)slack-=md*6;
                    if(slack>best)picked=h;
                }''')
s=s.replace('if(rel==goal()){','''if(method>=3){
                if(best==-10000)continue;
                used.insert(picked);
            }
            if(rel==goal()){''')
s=s.replace('int width=64<<(step%5);','''int width=64<<(step%5);
            if(method==5||method==6)width=64<<(step%4);''')
s=s.replace('int(seconds*340)', 'int(seconds*(repair/10==1?600:repair/10==2?830:340))')
s=s.replace('p.experiment=stoi(argv[3]);','p.experiment=stoi(argv[3])%100;p.repair=stoi(argv[3])/100;')
s=s.replace('p.mode=1;', 'p.mode=1;p.noise=0;')
Path('repair.cpp').write_text(s)
