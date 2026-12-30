"""Extend the isolated research runner. Production headers stay untouched."""
from pathlib import Path
q=Path("experiment/research/relay")
p=q.parent/"phase/duel.cpp"
# The old A* configuration is unused. Some checkouts omit its initial_path field.
if 'initial_path' not in Path("experiment/src/search.hpp").read_text():
    # Match the generic search header used by the measured standalone beam executable.
    p.write_text(p.read_text().replace('#include "search.hpp"', '#include "../../src/search.hpp"')
                 .replace("o.initial_path=witness;","(void)witness;"))
def sub(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b)
s=(q/"fork.hpp").read_text()
sub('SavedNode>,3>', 'SavedNode>,5>')
sub('end[3]', 'end[5]')
sub('static moving::Fork cache;', '''static moving::Fork cache;
static moving::Fork roots[3]; // fit3 score only, widths 4096/8192/16384
static int checkpoint(int j){return j==0?5:8*j;}''')
sub('if(mode==31||mode==36)save.reset', '''int common=first<0?-first:(first==0?(period?period:upper):0);
    if(mode==37&&(save.origin!=start||save.upper!=upper||save.width!=width))
        save.reset(start,upper,width,false);
    if(mode==31||mode==36)save.reset''')
sub('for(int j=2;j>=0;--j)if(join>=8*(j+1)&&!save.layers[j].empty()){',
    '''if(mode==37)join=common;
        for(int j=4;j>=0;--j)if(join>=checkpoint(j)&&!save.layers[j].empty()){''')
sub('at=8*(j+1);', 'at=checkpoint(j);')
sub('int j=depth/8;', 'int j=depth/8+1;')
sub('        if(mode==31||mode==36){','''        if(mode==37&&depth<common&&depth<32&&(depth==4||depth%8==7)){
            int j=(depth+1)/8;
            // Only the common reverse prefix qualifies. Continuations keep their own links.
            save.layers[j]=layer;
            save.end[j]=history.size();
            save.trace.insert(save.trace.end(),history.begin()+save.trace.size(),history.end());
        }
        if(mode==31||mode==36){''')
(q/"fork.hpp").write_text(s)
s=(q/"pipe.cpp").read_text()
sub('    if(t.method>=31){','''    if(t.method==37){
        if((t.width!=4096&&t.width!=8192&&t.width!=16384)||t.first>0||lag||t.slack)
            throw std::logic_error("unsupported reverse prefix");
        auto& r=roots[t.width==4096?0:t.width==8192?1:2];
        return moving::forked<true>(r,37,0,0,*atlas,b,t.width,t.first,t.period,upper,end,&learned_pass);
    }
    if(t.method==17)return search(&ranker);
    if(t.method>=31){''')
sub('#include "fast.hpp"', '#include "select.hpp"')
sub('if(!j)cache.reset(x.b,0,0,false);','if(!j){cache.reset(x.b,0,0,false);for(auto& r:roots)r.reset(x.b,0,0,false);}')
sub('int a=(j+offset)%trials.size();','int a=j;')
sub('        std::vector<Trial> trials;', '        if(file=="stop")return 0;\n        std::vector<Trial> trials;')
(q/"engine.cpp").write_text(s)
s=(q/"fast.hpp").read_text()
sub('        cache.reset(c.b,0,0,false);','''        cache.reset(c.b,0,0,false);
        for(auto& r:roots)r.reset(c.b,0,0,false);''')
sub('        int split=-1;', '''        // Dispatch on opening progress only. An optional last route protects high lower bounds.
        int route=2*((four>=102)+(four>=110))+(seed==four);
        if(menu[0].method==-21&&lower>=menu[0].width)route=6;
        bool active=true;
        int split=-1;''')
sub('            if(t.method<0)continue;', '''            if(t.method==-20){active=route==t.first;continue;}
            if(!active||t.method<0)continue;''')
(q/"select.hpp").write_text(s)
