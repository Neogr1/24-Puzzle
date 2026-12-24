from pathlib import Path
s=Path('../v4/mix.cpp').read_text().replace('#include <algorithm>','#include <algorithm>\n#include <fstream>')
s=s.replace('#include "rank','#include "../v4/rank').replace('uint64_t hash;int score;','uint64_t hash;int score;Board pos{},c{},d{};')
s=s.replace('    struct Answer',Path('features.inc').read_text()+'    struct Answer')
s=s.replace('priority(b,root.z,rank)','initScore(root,rank)').replace('priority(a.b,z,rank)','initScore(a,rank)').replace('c.score=update(a,c,rank);','c.score=delta(a,c,rank,m);').replace('if(c.score!=priority(c.b,c.z,rank)','Node copy=c;if(c.score!=initScore(copy,rank)')
s=s.replace('p.tables();','p.tables();p.load();').replace('arm>=2','arm>=9')
s=s.replace('p.mode=arm;', '''p.mode=1;
        constexpr int weights[]={0,6,10,3,8,6,10,7,8};
        p.blend=weights[arm];p.useReverse=arm!=5&&arm!=6;p.quad=arm!=7;p.pairOn=arm!=8;''')
Path('pilot.cpp').write_text(s)
