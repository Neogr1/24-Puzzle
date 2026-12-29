"""Separate post-hoc executable. Retain the original early and middle stage for controls."""
from pathlib import Path
q=Path('experiment/research/relay')
s=(q/'pipe.cpp').read_text().replace('#include "fast.hpp"','#include "guard.hpp"')
assert s.count('    if(t.method==18)')==1
s=s.replace('    if(t.method==18)','    if(t.method==17)return search(&ranker);\n    if(t.method==18)')
(q/'guard.cpp').write_text(s)
s=(q/'fast.hpp').read_text()
flags='        const bool plateau=seed==four,long_path=four>=110,short_stall=plateau&&four<102;'
assert s.count(flags)==1
s=s.replace(flags,'')
s=s.replace('        int tag=100;',flags+'''
        bool earlyLong=false,earlyMid=false;
        int tag=100;''')
s=s.replace('            step({15,-5,0,2048});step({10,-3,0,2048});',
            '            if(!earlyLong)step({15,-5,0,2048});\n            step({10,-3,0,2048});')
s=s.replace('if(!plateau&&four>=102&&!long_path)','if(!earlyMid&&!plateau&&four>=102&&!long_path)')
s=s.replace('            if(t.method<0)continue;', '''            if(t.method==-13){
                // Bring one existing scheduled pass forward and skip its previous position.
                if(long_path)earlyLong=step({15,-5,0,2048});
                else if(!plateau&&four>=102)earlyMid=step({16,0,0,8192});
                continue;
            }
            if(t.method<0)continue;''')
assert s.count('earlyLong')==3 and s.count('earlyMid')==3
(q/'guard.hpp').write_text(s)
