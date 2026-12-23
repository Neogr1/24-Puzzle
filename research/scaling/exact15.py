"""Materialize existing 15-Puzzle archives with checksum verification."""
import hashlib,itertools,lzma,subprocess,sys
from pathlib import Path
def unpack(repo,dest):
    dest.mkdir(parents=True,exist_ok=True)
    for k,group in enumerate(((0,1,2,3,4,5),(8,9,10,12,13,14),(6,7,11))):
        path=repo/'db'/'663'/('_'.join(map(str,group))+'.ranked.bin')
        _,transform,layout,bits,codec,count,sha=Path(str(path)+'.pdbmeta').read_text().split()
        assert (transform,layout,bits)==('md','byte','8')
        f=Path(str(path)+'.pdb.'+codec)
        data=lzma.decompress(f.read_bytes()) if codec=='xz' else subprocess.check_output(['zstd','-dc',f])
        assert len(data)==int(count)
        md=[[abs(t//4-p//4)+abs(t%4-p%4)for p in range(16)]for t in group]
        # Recursive prefix accumulation avoids six repeated MD lookups for each entry.
        decoded=bytearray(len(data));idx=0
        def visit(d,used,dist):
            nonlocal idx
            if d==len(group):
                decoded[idx]=dist+2*data[idx];idx+=1;return
            for p in range(16):
                if not used>>p&1:visit(d+1,used|1<<p,dist+md[d][p])
        visit(0,0,0)
        assert idx==len(data) and hashlib.sha256(decoded).hexdigest()==sha
        (dest/f'{k}.raw').write_bytes(decoded)
        print(k,len(data),sha,flush=True)
if __name__=='__main__':unpack(Path(sys.argv[1]),Path(sys.argv[2]))
