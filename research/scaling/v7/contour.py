from pathlib import Path
s=Path('../v6/solver.cpp').read_text().replace('idx==4?"a"', 'idx==4?"../v6/a"')
s=s.replace('int md=0;};','int md=0,g=0,wait=0;};')
s=s.replace('int w,n;','int w,n,option=0;')
s=s.replace('int side=0; vector', '''int kind=startZ<0?option:0;
        int delay=kind?(kind>10?2:1):0;
        int mult[]={0,0,3000,6000,9000,12000,0,3000,6000,9000,12000};
        int variant=kind>10?kind-10:kind;
        int alpha=mult[variant];
        int side=0; vector''')
s=s.replace('for(int depth=0;depth<upper-1&&!cur.empty();depth++){','for(int depth=0;depth<(upper-1)*(delay+1)&&!cur.empty();depth++){')
s=s.replace('++out.expanded;', '''if(a.wait){
                    --a.wait;next.push_back(a);continue;
                }
                ++out.expanded;''')
s=s.replace('if(md+depth+1>=upper)', 'if(md+a.g+1>=upper)')
s=s.replace('Node c=a;c.md=md;','Node c=a;c.g++;c.md=md;c.wait=(md>a.md)==(variant<=5)?delay:0;')
s=s.replace('int(out.path.size())!=depth+1','int(out.path.size())!=c.g')
s=s.replace('auto cmp=[](const Node& a,const Node& b){return a.score!=b.score?a.score<b.score:a.hash<b.hash;};','''auto cmp=[=](const Node& a,const Node& b){
                    int x=a.score+a.g*alpha,y=b.score+b.g*alpha;
                    return x!=y?x<y:a.hash<b.hash;
                };''')
s=s.replace('for(auto& a:next){hist.push_back','for(auto& a:next)if(!delay||a.g==1+(a.trace==UINT32_MAX?0:hist[a.trace].depth)){hist.push_back')
s=s.replace('uint8_t move,side;','uint8_t move,side;uint16_t depth=0;')
s=s.replace('a.prev[side],uint8_t(side)}','a.prev[side],uint8_t(side),uint16_t(a.g)}')
s=s.replace('int arg=stoi(argv[3]);','p.option=stoi(argv[3]);int arg=106;')
Path('contour.cpp').write_text(s)
