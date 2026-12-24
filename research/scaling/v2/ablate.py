from pathlib import Path
from run import run
import subprocess
s=Path('window.cpp').read_text()
s=s.replace('if(!ans.path.empty()&&Clock::now()>=end-', 'if(arm==1&&!ans.path.empty()&&Clock::now()>=end-')
Path('/tmp/ablate.cpp').write_text(s)
subprocess.run(['g++','-O3','-march=native','-std=c++20','/tmp/ablate.cpp','-o','/tmp/ablate'],check=True)
run('test',32,2026122600,lambda w:[('/tmp/ablate',[0],4.70,'a')])
