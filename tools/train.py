#!/usr/bin/env python3
"""Train optional learned ordering model from exact distance labels."""
import argparse
import numpy as np
import torch
from torch import nn
def main():
    p=argparse.ArgumentParser()
    p.add_argument('data'); p.add_argument('output'); p.add_argument('--epochs',type=int,default=30); p.add_argument('--hidden',type=int,default=64); p.add_argument('--seed',type=int,default=42)
    a=p.parse_args(); torch.manual_seed(a.seed); torch.set_num_threads(2)
    rows=np.loadtxt(a.data,delimiter=',',skiprows=1,ndmin=2,dtype=np.int32)
    if rows.shape[1]!=26 or len(rows)<20: raise ValueError('Need at least 20 exact distance,board rows')
    rows=np.unique(rows,axis=0); board=rows[:,1:]; pos=np.argsort(board,axis=1); tile=np.arange(25)
    x=np.stack(((pos//5-tile//5)/4,(pos%5-tile%5)/4),axis=-1).reshape(-1,50).astype(np.float32)
    y=rows[:,0].astype(np.float32); order=np.random.default_rng(a.seed).permutation(len(y)); split=max(1,int(len(y)*.9)); tr,va=order[:split],order[split:]
    device='cuda' if torch.cuda.is_available() else 'cpu'; X=torch.tensor(x,device=device); Y=torch.tensor(y,device=device)
    net=nn.Sequential(nn.Linear(50,a.hidden),nn.ReLU(),nn.Linear(a.hidden,1)).to(device); opt=torch.optim.AdamW(net.parameters(),lr=.003)
    for epoch in range(a.epochs):
        for batch in np.array_split(np.random.default_rng(a.seed+epoch).permutation(tr),max(1,len(tr)//256)):
            pred=net(X[batch]).squeeze(-1); loss=nn.functional.smooth_l1_loss(pred,Y[batch]); opt.zero_grad(); loss.backward(); opt.step()
    with torch.no_grad(): print('validation MAE (same shallow dataset distribution):',float((net(X[va]).squeeze(-1)-Y[va]).abs().mean()))
    weights=[net[0].weight,net[0].bias,net[2].weight,net[2].bias]
    with open(a.output,'w') as f:
        f.write(f'P24MLP1 50 {a.hidden}\n')
        for w in weights: f.write(' '.join(format(float(v),'.9g') for v in w.detach().cpu().flatten())+'\n')
if __name__=='__main__': main()
