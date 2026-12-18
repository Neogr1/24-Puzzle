from pathlib import Path
import sys
from score_dfs_guard import *
def compare(rows):
    print('| 번호 | 도달 방식 | 미도달 방식 | 첫 분기점 | 도달 경로의 다음 수 | 먼저 방문한 다른 수와 확장 수(백만) |')
    print('|---:|---|---|---|---|---|')
    for i in IDS:
        for m in (0,1,2):
            a,b=rows[i,m],rows[i,3]
            if bool(a['path'])==bool(b['path']):continue
            if b['path']:a,b=b,a
            path=a['path']
            ca,wa=trace(a)
            cb,wb=trace(b)
            for j in range(5):
                p=path[:j]
                if p not in cb:break
                def before(c):
                    seq=[x[0] for x in c[p]]
                    return seq[:seq.index(path[j])]
                if set(before(ca))!=set(before(cb)):
                    work=', '.join(f"{x} {wb[p+x]/1e6:.2f}" for x in before(cb) if p+x in wb)
                    print('|',i,'|',NAMES[a['mode']],'|',NAMES[b['mode']],'|',p or '시작','|',path[j],'|',work or '없음','|')
                    break
            else: print('|',i,'|',NAMES[a['mode']],'|',NAMES[b['mode']],'| 5수 내 동일 | | |')
if __name__=='__main__':compare(load(sys.argv[1]))
