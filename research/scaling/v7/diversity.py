from pathlib import Path
s=Path('../v6/solver.cpp').read_text().replace('idx==4?"a"', 'idx==4?"../v6/a"')
s=s.replace('int md=0;};','int md=0;int family=0,pen=0;};')
s=s.replace('int w,n;','int w,n,option=0;')
s=s.replace('int side=0; vector', '''bool global=startZ<0;
        int div=global?option:0;
        vector<int> counts(width);
        int side=0; vector''')
s=s.replace('next.clear();fill(slots.begin()', '''if(depth%12==0)for(int i=0;i<int(cur.size());i++)cur[i].family=i;
            next.clear();fill(slots.begin()''')
s=s.replace('if(int(next.size())>width){','''if(div&&int(next.size())>width){
                fill(counts.begin(),counts.end(),0);
                for(auto& a:next)counts[a.family]++;
                int scale[]={0,1500,3500,7000,14000,23000};
                if(div<=5)for(auto& a:next)a.pen=scale[div]*(bit_width(unsigned(counts[a.family]))-1);
                if(div>=6){
                    // Keep the best child of each lineage eligible at full priority.
                    vector<int> best(width,INT32_MAX);
                    for(auto& a:next)best[a.family]=min(best[a.family],a.score);
                    for(auto& a:next)a.pen=(a.score!=best[a.family])?(div-5)*9000:0;
                }
            }
            if(int(next.size())>width){''')
s=s.replace('a.score!=b.score?a.score<b.score','a.score+a.pen!=b.score+b.pen?a.score+a.pen<b.score+b.pen')
s=s.replace('if(hist.size()+next.size()', '''#ifdef DIAG
            if(global && width==160 && first==1000 && (depth+1)%12==0){
                fill(counts.begin(),counts.end(),0);
                for(auto& a:next)counts[a.family]++;
                cerr<<"lineage,"<<div<<","<<depth+1<<","<<next.size()<<","<<count_if(counts.begin(),counts.end(),[](int x){return x>0;})<<","<<*max_element(counts.begin(),counts.end())<<"\\n";
            }
#endif
            if(hist.size()+next.size()''')
s=s.replace('int arg=stoi(argv[3]);','p.option=stoi(argv[3]);int arg=106;')
Path('div.cpp').write_text(s)
