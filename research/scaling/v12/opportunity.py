from pathlib import Path
s=Path('v12.cpp').read_text()
s=s.replace('bool on=pdb.mode&&', 'bool on=stage<4&&pdb.mode&&')
s=s.replace('                        if(val>best)', '''                        if(pdb.mode/10>=4){
                            int gap=pdb.sum(a.pos,a.b[a.z]);
                            val-=gap*(pdb.weight*.00005);
                        }
                        if(val>best)''')
s=s.replace('                if(slack>best)', '''                if(pdb.mode/10>=5){
                    const int gap=pdb.sum(inv(r),r[zs[i]]);
                    slack-=gap*(pdb.weight/1000);
                }
                if(slack>best)''')
s=s.replace('int trials=choice==1?3:', 'int trials=pdb.mode/10==6?8:choice==1?3:')
Path('opportunity.cpp').write_text(s)
