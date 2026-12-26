"""Fold training-time board symmetries to make one self-contained C++ file."""
from pathlib import Path
def sym(i,r):
    x,y=i%7,i//7
    if r&1:x,y=y,x
    if r&2:x=6-x
    if r&4:y=6-y
    return 7*y+x
def quarter(k,r):
    out=0
    for j in range(4):
        c=k%10;k//=10;x,y=c%3-1,c//3-1;a,b=j%2,j//2
        if r&1:x,y,a,b=y,x,b,a
        if r&2:x=-x;a=1-a
        if r&4:y=-y;b=1-b
        out+=(9 if c==9 else 4+x+3*y)*10**(a+2*b)
    return out
tile=[min(sym(i,r)*49+sym(t,r)for r in range(8))for i in range(49)for t in range(49)]
patch=[min(quarter(k,r)for r in range(8))for k in range(10000)]
def fold(vals,ids):
    assert all(vals[i]==vals[k]for i,k in enumerate(ids))
    return [vals[i]for i in sorted(set(ids))]
models=[]
for file in ('../v5/refined/phase1_7.txt','../v6/a6_7.txt','../v8/mix11_7.txt','../v9/dist7.txt'):
    v=list(map(int,Path(file).read_text().split()))
    assert len(v)==13026
    t=fold(v[:2401],tile)
    q=fold(v[3026:],patch)
    models.append(t+v[2401:3026]+q)
print(len(t),625,len(q),len(models[0])*8)
s=Path('v11.cpp').read_text()
assert len(t)==325 and len(q)==1330
arrays='\n'.join('    {'+','.join(map(str,m))+'},' for m in models)
helpers=r'''
// Expand learned parameters only at canonical square and tile positions.
// The sparse input has 4 x 2,280 signed 16-bit parameters.
static constexpr int16_t packed_weights[4][2280]={
''' +arrays+ r'''
};
struct Symmetry{
    int tile[2401],square[10000];
    static int transform(int i,int r){
        int x=i%7,y=i/7;
        if(r&1)swap(x,y);
        if(r&2)x=6-x;
        if(r&4)y=6-y;
        return 7*y+x;
    }
    static int patch(int k,int r){
        int id=0;
        constexpr int pow10[]={1,10,100,1000};
        for(int j=0;j<4;j++,k/=10){
            int c=k%10,x=c%3-1,y=c/3-1,a=j%2,b=j/2;
            if(r&1){swap(x,y);swap(a,b);}
            if(r&2){x=-x;a=1-a;}
            if(r&4){y=-y;b=1-b;}
            id+=(c==9?9:4+x+3*y)*pow10[a+2*b];
        }
        return id;
    }
    Symmetry(){
        int count=0;
        for(int k=0;k<2401;k++){
            int m=k;
            for(int r=1;r<8;r++)m=min(m,49*transform(k/49,r)+transform(k%49,r));
            tile[k]=m==k?count++:tile[m];
        }
        if(count!=325)throw logic_error("tile orbit");
        count+=625;
        for(int k=0;k<10000;k++){
            int m=k;
            for(int r=1;r<8;r++)m=min(m,patch(k,r));
            square[k]=m==k?count++:square[m];
        }
        if(count!=2280)throw logic_error("patch orbit");
    }
};
'''
s=s.replace('struct Puzzle{',helpers+'\nstruct Puzzle{')
i=s.index('        ifstream f(idx==6')
s=s[:i]+'''        static const Symmetry index;
        if(idx<3||idx>6)throw logic_error("bad model");
        const auto& wts=packed_weights[idx-3];
'''+s[s.index('        for(int i=0;i<n;i++)for(int t=0;t<n;t++){',i):]
s=s.replace('f>>single[i][t];','single[i][t]=wts[index.tile[49*i+t]];')
i=s.index('        int pair[625];')
s=s[:i]+'''        const auto* pair=wts+325;
        for(int k=0;k<10000;k++)square[k]=wts[index.square[k]];
'''+s[s.index('        for(int i=0;i<n;i++)for(int m=0;m<5;m++){',i):]
Path('standalone.cpp').write_text(s)
