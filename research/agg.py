import pickle, sys
from collections import defaultdict
sys.path.insert(0, '/tmp/p5research/scripts')
from analyze import short
def load(t):
    out = pickle.load(open(f'/tmp/p5research/{t}.pkl', 'rb'))
    ev = defaultdict(dict); hd = defaultdict(set)
    for o in out:
        for k, d in o['ev'].items():
            ev[k].update(d); hd[k].add(o['header'])
    return out, ev, hd
