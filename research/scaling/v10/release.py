from packed import *
from refine import refine
s=pack(refine(instrument(v9))).replace('48-puzzle v9','48-puzzle v10').replace('p.option<0||p.option>9999','p.option!=0&&p.option!=5')
Path('v10.cpp').write_text(s)
