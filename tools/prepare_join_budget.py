"""Build the second time-reserve comparison from the identical first harness."""
from pathlib import Path
s=Path('tests/rim_study.cpp').read_text()
def change(old,new):
    global s
    assert s.count(old)==1,old
    s=s.replace(old,new)
change('{"base","save8","save12","alternate"}','{"base","save12","pace","even"}')
change('    double checkpoint=0,','    double unit=0,checkpoint=0,')
change('            (j%2?diverse:normal).pass(widths[j],salt(j),end,path,found,lb);','''            auto tick=elapsed();
            (j%2?diverse:normal).pass(widths[j],salt(j),end,path,found,lb);
            if(j==2)unit=elapsed()-tick;''')
change('''        }else if(m!=3)e.wide(m==1?800:m==2?1200:0);
        e.finish(!radius&&m==3);''','''        }else{
            double left=std::max(0.,4.7-std::chrono::duration<double>(spent).count());
            double pace=std::min({1.7,.45*left,1.25*e.unit});
            double reserve=m==0?0.:m==1?1.2:m==2?pace:.50*left;
            e.wide(int(1000*reserve));
        }
        e.finish(false);''')
change('int size=local?96:128,stride=local?8:16,offset=local?0:group==0?0:128;', 'int size=128,stride=local?8:16,offset=local?96:group==0?128:256;')
change("<<e.first<<','<<e.mid<<','<<e.path", "<<e.unit<<','<<e.first<<','<<e.mid<<','<<e.path")
Path('tests/join_budget.cpp').write_text(s)
