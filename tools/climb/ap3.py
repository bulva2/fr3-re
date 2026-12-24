from h import *
import h, pathlib
f=sys.argv[1]; setup(f); h.body=body
put_src(f,int(sys.argv[2],16),open(sys.argv[3]).read().split('\n',1)[1])
