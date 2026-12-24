from pathlib import Path
s=Path('zip.cpp').read_text()
s=s.replace('// Sliding-puzzle v6. 0 reproduces v5 next, 100 adds a bound, 10k selects new table k.', '// v7, CPU-only alternating repair of an incumbent path. Run from research/scaling/v7.')
s=s.replace('        vector<string> pool;','').replace('                pool.push_back(got.path);','')
s=s.replace('            int scheme=plan?4:0;\n            int elite=0;','')
s=s.replace('bool repair=scheme&&','bool repair=plan&&').replace('up*(scheme==1?30:scheme==2?50:scheme==3?70:60)','up*60')
i=s.index('                if(scheme==5');j=s.index('                Board a=advance',i)
s=s[:i]+'''                // Preserve one end, then search from the other end back to the cut.
                if(j%2)lhs=cut;else rhs=cut;
                head=ans.path.substr(0,lhs);tail=ans.path.substr(up-rhs);
'''+s[j:]
i=s.index('                if(scheme==7');j=s.index('                if(plan==6',i)
s=s[:i]+'''                first=lhs?0:1000;
'''+s[j:]
i=s.index('                if(elite==1)');j=s.index('            }\n            auto got',i)
s=s[:i]+s[j:]
s=s.replace('p.option=stoi(argv[3]);int arg=106;', '''p.option=stoi(argv[3]);if(p.option<0||p.option>17)return 2;
    int arg=106;''')
s=s.replace('if(arg!=0&&(arg<100||arg>107))return 2;', '')
s='\n'.join(line.rstrip()for line in s.splitlines())+'\n'
Path('v7.cpp').write_text(s)
