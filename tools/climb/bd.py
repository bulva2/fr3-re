"""bd.py <file> <addr> <out>: writes the function's present text to a base file (first line a comment, then the function)"""
import os, sys
os.environ['FR3SRC'] = sys.argv[1]
from var import body
open(sys.argv[3], 'w').write('// %s\n' % sys.argv[2] + body(int(sys.argv[2], 16)))
