"""autotool.py <src file> <address> <secs>: builds the search for one function by itself, for any function (workers: autotoolm.py)
 1. checks that the slot model predicts our own compile, and picks the way of handling scopes that starts best
 2. makes source changes from the function's text: other spellings, statements and tests without effect, variables merged, split or copied, clamps written out
 3. compiles each, drops those with other instructions, and keeps ONE change per different effect on the compiler's list of variables
 4. combines changes with different effects (pairs, then more), climbs over declaration order and scope offline, compiles the best
 keeps the best text in ref/climb/auto_<addr>.c. Env W=<workers>, FILE=<variant to start from>"""
import os, sys
if __name__ == '__main__':
    os.environ['FR3SRC'] = sys.argv[1].replace('\\', '/'); os.environ['NO_CSV'] = '1'
    from autotoolm import run
    main = sys.modules['__main__']; del main.__file__
    run(int(sys.argv[2], 16), float(sys.argv[3]), int(os.environ.get('W', 10)))
