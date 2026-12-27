from pathlib import Path
pairs=[Path(f'/tmp/mine18-{j}').stat().st_size//104 for j in range(9)]
print('pairs',pairs)
print('fit',sum(pairs[:8]),'anchors',8*26000,'comparisons',sum(pairs[:8])-8*26000)
print('diagnostic',pairs[8]-26000)
