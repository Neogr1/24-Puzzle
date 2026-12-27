from pathlib import Path
base=Path('../v15/cache.cpp').read_text().replace('struct Puzzle{','struct Puzzle{int mode=0;').replace('p.option=stoi(argv[3]);','p.option=5;p.mode=stoi(argv[3]);')
def save(s,name):
    Path(name+'.cpp').write_text(s)
    s=s.replace('struct Puzzle{','struct Puzzle{uint64_t left=0,total=0;').replace('Answer ans;passes=0;', 'total=left=uint64_t(seconds*1000000);Answer ans;passes=0;').replace('if((out.expanded&63)==0&&Clock::now()>=end)return out;', 'if(!left)return out;--left;').replace('Clock::now()<end','left>0').replace('Clock::now()>=end-chrono::milliseconds(int(seconds*(100)))','left<=total/10').replace('Clock::now()>=end','!left')
    Path('fixed'+name+'.cpp').write_text(s)
