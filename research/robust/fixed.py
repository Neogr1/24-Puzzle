"""Generate standalone diagnostic code. Complete any pass crossing the cap.
Only count improvements whose final expansion was within the cap."""
from pathlib import Path
import sys
here=Path(__file__).resolve().parent
def replace(s,a,b):
    assert s.count(a)==1,a
    return s.replace(a,b)
def build():
    h=(here/'robust.hpp').read_text()
    h=replace(h,'int arm){','int arm,std::ostream& log){')
    h=replace(h,'end=start+std::chrono::milliseconds(4900)','end=Clock::time_point::max()')
    h=replace(h,'seconds_left(end)<.02','t.beam_e>=4500000')
    h=replace(h,'if(t.passes==1)',"""log<<c.id<<','<<arm<<','<<t.passes<<','<<p.m<<','<<p.f<<','<<p.p<<','<<p.w<<','<<t.beam_e<<','<<r.path<<std::endl;
        if(t.passes==1)""")
    h=replace(h,'if(arm!=32)','if(arm!=32&&arm!=33)')
    h=replace(h,'for(int j=0;j<9;', 'int prefix=arm==33&&t.relative>=110?6:9;\n    for(int j=0;j<prefix;')
    h=replace(h,'step({11,181,0,16384},60,8);\n        step({12','step({11,181,0,16384},arm==33?40:60,8);\n        step({12')
    h=replace(h,'    step(compact[9]);','    for(int j=prefix;j<9;++j)step(compact[j]);\n    if(arm==32)step(compact[9]);')
    h=replace(h,'    step(compact[10]);','    if(arm==33)step(compact[9]);\n    step(compact[10]);')
    s=(here/'paired.cpp').read_text()
    s=replace(s,'#include "robust.hpp"',h.replace('#pragma once',''))
    s=s[:s.index('        out<<"case')] + '''        out<<"case,arm,pass,model,first,period,width,expanded,path"<<std::endl;
        for(int i=begin+j;i<end;i+=workers)
            for(int m:{32,33})robust_search(data[i],h,m,out);
''' +s[s.index('        _exit(0);'):]
    return s
def inputs():
    from test32 import all_inputs
    for i,k,*b in all_inputs():
        if i in (48,143,351,420,1012,1014,1018,1048):yield i,k,b
if __name__=='__main__':
    if sys.argv[1]=='--code':print(build())
    elif sys.argv[1]=='--input':
        for i,k,b in inputs():print(i,-1,*b)
