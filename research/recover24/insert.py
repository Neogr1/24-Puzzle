"""Apply a single extra learned pass to the separate byte build."""
from pathlib import Path
p=Path('experiment/research/robust/early.hpp')
s=p.read_text()
assert 'm==17?' not in s
s=s.replace('inline std::string early_search','static const FastEdge learned_pass(EdgeRank("fit3.txt"));\ninline std::string early_search')
s=s.replace('auto a=p.m>=11?', 'auto a=p.m==17?search(&learned_pass):p.m>=11?')
s=s.replace('    for(int j=0;j<prefix;++j)if(!step(compact[j]))break;', '''    for(int j=0;j<prefix;++j)if(!step(compact[j]))break;
    step({17,0,24,4096});''')
p.write_text(s)
