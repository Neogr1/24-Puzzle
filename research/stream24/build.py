"""Build a separate fixed-node / wall-clock harness from the archived Prism runner."""
from pathlib import Path
R=Path('research/stream24')
q=Path('experiment/research/relay')
p=q.parent/'relative_beam.cpp'
s=p.read_text()
def sub(old,new):
    global s
    assert s.count(old)==1,old
    s=s.replace(old,new)
sub('struct Answer {','static long long node_limit=LLONG_MAX;\nstruct Answer {')
sub('    const ComponentSupplement* aux=nullptr;', '    unsigned tag=0;\n    const ComponentSupplement* aux=nullptr;')
sub('        const bool common=z==-1||z==24;', '        tag=(z==-1?1:z+2);\n        const bool common=z==-1||z==24;')
def limit():
    sub('if((ans.expanded&255)==0&&Clock::now()>=deadline)return ans;',
        'if(ans.expanded>=node_limit||((ans.expanded&255)==0&&Clock::now()>=deadline))return ans;')
limit()
p.write_text(s)
s=(q/'fork.hpp').read_text()
limit()
(q/'fork.hpp').write_text(s)
s=s[s.index('template<bool Cache=false'):]
s='namespace moving {\n'+s
sub('Answer forked(', 'Answer accelerate(')
sub('else if(save.origin==start','else if((mode==32||mode==37)&&save.origin==start')
sub('    int side=0;', '''    std::vector<Pick> picks;
    if(meter.strategy&4)picks.reserve(width*3);
    int side=0;''')
a=s.index('        for(auto& n:layer){')
b=s.index('        for(auto& n:next){',s.index('next.resize(keep);'))
s=s[:a]+(R/'loop.inc').read_text()+s[b:]
(q/'accelerate.hpp').write_text((R/'core.inc').read_text()+s)
s=(q/'windowed.cpp').read_text()
sub('#include "wave.hpp"','#include "wave.hpp"\n#include "accelerate.hpp"')
sub('        return moving::run<true>(*atlas,b,t.width', '''        if(moving::meter.strategy)return moving::accelerate<true>(cache,0,0,0,*atlas,b,t.width,t.first,t.period,upper+t.slack,end,score);
        return moving::run<true>(*atlas,b,t.width''')
for a in ['r,37,0,0','cache,t.method,t.tail,t.cut']:
    old='return moving::forked<true>('+a+',*atlas,b,t.width,t.first,t.period,upper,end,&learned_pass);'
    sub(old,'if(moving::meter.strategy)'+old.replace('forked','accelerate')+'\n        '+old)
sub('        auto tick=Clock::now();','''        if(trials.size()<2||trials.front().method!=-60||rows.front().upper!=-1)return 5;
        moving::meter.strategy=trials.front().first;
        moving::meter.cap=trials.front().period;
        trials.erase(trials.begin());
        for(auto t:trials)if(t.slack||t.method==33||t.method==36||(t.method>=20&&t.method<27))return 6;
        auto tick=Clock::now();''')
sub('#include "select.hpp"', '#include "stream.hpp"')
(q/'stream.cpp').write_text(s)
s=(q/'select.hpp').read_text()
sub('        cache.reset(c.b,0,0,false);','''        auto& meter=moving::meter;meter.start();
        moving::node_limit=meter.left;
        if(meter.cap)end=Clock::time_point::max();
        std::string curve;
        cache.reset(c.b,0,0,false);''')
sub('return path.empty()||','return meter.left>0&&(path.empty()||')
sub('seconds_left(end)>=.02);','seconds_left(end)>=.02));')
sub('expanded+=a.expanded;passes++;','''expanded+=a.expanded;passes++;
            meter.left-=a.expanded;
            if(meter.left<0)throw std::logic_error("node cap");
            moving::node_limit=meter.left;''')
sub('                path=a.moves;', '''                path=a.moves;
                curve+=std::to_string(expanded)+"="+std::to_string(path.size())+" ";''')
sub('                return moving::run<true>(*atlas,c.b,p.w', '''                if(moving::meter.strategy)return moving::accelerate<true>(cache,0,0,0,*atlas,c.b,p.w,p.f,p.p,path.empty()?181:int(path.size()),end,score);
                return moving::run<true>(*atlas,c.b,p.w''')
sub('track,updates','track,updates,curve,mode,cap,queries,hits,skipped,ranked')
sub("<<updates<<std::endl;", """<<updates<<','<<curve<<','<<meter.strategy<<','<<meter.cap<<','<<meter.queried<<','<<meter.hits<<','<<meter.delayed<<','<<meter.ranked<<std::endl;""")
(q/'stream.hpp').write_text(s)
