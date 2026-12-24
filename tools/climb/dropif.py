"""dropif.py <src file> <addr> <secs>: tests whose body the compiler drops (`if (x) y = z;`, scrltext.c's solution), for every place, condition and body.
 Compiles them, keeps those without code of their own, one per different effect on the variable list, then climbs over the declaration order. Env W, FILE, CT (climb secs, 1), MAXN (variants compiled)"""
import os, sys
if __name__ == '__main__':
    os.environ['FR3SRC'] = sys.argv[1].replace('\\', '/'); os.environ['NO_CSV'] = '1'
    main = sys.modules['__main__']; del main.__file__
    from dropifm import run
    run(int(sys.argv[2], 16), float(sys.argv[3]), int(os.environ.get('W', 5)))
