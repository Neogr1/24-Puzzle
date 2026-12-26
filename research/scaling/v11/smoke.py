from pathlib import Path
import subprocess, tempfile,csv
with tempfile.TemporaryDirectory()as tmp:
    board=list(range(49))
    seq=[board.copy()]
    for q in [47,40,39,32,31,38,37,44,45,46]:
        i=board.index(48)
        board[i],board[q]=board[q],board[i]
        seq.append(board.copy())
    data=''.join(' '.join(map(str,[i,1,*a]))+'\n'for i,a in enumerate(seq))
    p=subprocess.run([str(Path('local11').resolve()),'7','0.20','5'],input=data,text=True,capture_output=True,cwd=tmp,check=True)
    rows=list(csv.DictReader(p.stdout.splitlines()))
    assert len(rows)==len(seq)
    from solve import verify
    for i,(row,b) in enumerate(zip(rows,seq)):
        assert int(row['case'])==i and 0<=len(row['path'])==int(row['length'])<=i
        verify(b,row['path'])
    print(len(seq),'solutions replayed from an empty working directory')
