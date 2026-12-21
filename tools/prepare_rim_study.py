"""Test-only additions to the generated JoinBeam. Run after instrument_join.py."""
from pathlib import Path
p=Path('tests/join_layer.hpp')
s=p.read_text()
def change(key,new):
    global s
    assert s.count(key)==1,key
    s=s.replace(key,new)
change('static constexpr int radius=10;', 'static inline int radius=10;')
change('    const Rim* rim=nullptr;', '''    int hit=-1;
    const Rim* rim=nullptr;''')
change('best=std::move(p);++stats.improvements;', 'hit=int(it->second.size());best=std::move(p);++stats.improvements;')
p.write_text(s)
