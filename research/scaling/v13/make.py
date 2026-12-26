from pathlib import Path
s=Path('../v12/adaptive.cpp').read_text()
s=s[:s.index('    int pick(')]+'\n#include "extra.h"\n    '+s[s.index('int pass=0;'):]
s=s.replace('p.pdb.load(stoi','p.setup(stoi').replace('#include "pdb.h"','#include "../v12/pdb.h"')
s=s.replace('pdb.weight*.00005','(strategy==1||strategy==2?0.05:0.2)').replace('gap*(pdb.weight/1000)','gap*(strategy==1||strategy==2?1:4)')
Path('solver.cpp').write_text('#include <cassert>'+chr(10)+s)
