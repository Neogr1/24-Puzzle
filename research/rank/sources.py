"""Extract frozen training witnesses from the earlier uniform-board archives."""
import csv,sys,pathlib
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent.parent/'full'))
from score import replay
seen=set()
for prefix,folder in zip(('U','F','H'),sys.argv[1:],strict=True):
    data=[r for p in pathlib.Path(folder).glob('rev8_*.csv') for r in csv.DictReader(p.open())]
    assert len(data)==100
    for row in sorted(data,key=lambda r:int(r['case'])):
        board=list(map(int,row['board'].split()))
        assert tuple(board) not in seen
        replay(board,row['path'])
        seen.add(tuple(board))
        print(prefix+row['case'],row['path'],*board)
