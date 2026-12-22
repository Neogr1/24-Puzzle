from inputs import all_inputs
from validate import validate
from pathlib import Path
import sys
if __name__=='__main__':validate(Path(sys.argv[1]),build=all_inputs,cross=True)
