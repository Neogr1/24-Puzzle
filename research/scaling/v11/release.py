from slim import *
Path('v10mem.cpp').write_text(hwm(base))
Path('v11.cpp').write_text(hwm(slim(defer(compact(base)))).replace('48-puzzle v10','48-puzzle v11'))
