from pathlib import Path
s=Path('choose.cpp').read_text()
s=s.replace('int mode=0;', 'uint64_t left=0,total=0;int mode=0;')
s=s.replace('starts.clear();','total=left=uint64_t(seconds*1000000);starts.clear();')
s=s.replace('if((out.expanded&63)==0&&Clock::now()>=end)return out;', 'if(!left)return out;--left;')
s=s.replace('Clock::now()<end','left>0').replace('Clock::now()>=end-chrono::milliseconds(int(seconds*(100)))','left<=total/10').replace('Clock::now()>=end','!left')
Path('fixed.cpp').write_text(s)
