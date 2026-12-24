from h import *
import h
setup(sys.argv[1]); h.__dict__.update({k:v for k,v in globals().items() if k in ('match','SRC','small','shape')})
a=int(sys.argv[2],16); t=open(sys.argv[3]).read().split('\n',1)[1]
if len(sys.argv)>4: print(t[:int(sys.argv[4])])
h.show(a,t)
