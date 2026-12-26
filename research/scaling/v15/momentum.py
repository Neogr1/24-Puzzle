from generate import save
from pathlib import Path
s=Path('../v11/v11.cpp').read_text().replace('struct Puzzle{','struct Puzzle{int mode=0;uint64_t left=0,total=0;').replace('p.option=stoi(argv[3]);','p.option=5;p.mode=stoi(argv[3]);')
s=s.replace('int md=0;};','int md=0,trend=0;};').replace('c=a;c.md=e.md;', '''c=a;c.md=e.md;
        c.trend=(a.trend*decay/8)+(e.score-a.score);''')
s=s.replace('int mode=0;', 'int mode=0,decay=0;')
s=s.replace('        Answer out;', '''        Answer out;
        decay=mode/10==0?0:mode/10==1?4:mode/10==2?6:7;
        static constexpr int weights[]={0,1,2,4,6,-1,-2,-4,-6};
        int gain=weights[mode%10];''')
s=s.replace('keys.push_back({score,','keys.push_back({score+gain*(a.trend*decay/8+score-a.score)/8,')
save(s,'momentum')
