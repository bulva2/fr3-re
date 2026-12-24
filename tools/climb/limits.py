"""limits.py <src file> <addr> <secs>: gives the limits (MIN, MAX, CLAMP, ?:) of a function named variables in several ways, keeps the forms that don't change the code, combines them and fits declaration order and scope.
 Solved model_clutch_system: compiler temps can't be ordered, named variables can. Env W, FILE, FT (secs per fit, 1.2), OUT"""
import os, sys
if __name__ == '__main__':
    os.environ['FR3SRC'] = sys.argv[1].replace('\\', '/'); os.environ['NO_CSV'] = '1'
    main = sys.modules['__main__']; del main.__file__
    from limitsm import run
    run(int(sys.argv[2], 16), float(sys.argv[3]), int(os.environ.get('W', 5)))
