from pathlib import Path
s=Path('student.cpp').read_text().replace('p.policy=arm;', 'p.policy=arm?(w==6?3:4):0;').replace('arm>=8','arm>=2')
Path('next.cpp').write_text(s)
