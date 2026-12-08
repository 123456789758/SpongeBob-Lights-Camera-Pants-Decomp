"""Detects the game's translation units (source files) in the DOL.

Usage:
  python tools/tu_detect.py [START END]    # report the detected units that aren't split yet
  python tools/tu_splits.py [START END]    # write them into config/GQQE78/splits.txt and symbols.txt

START/END (hex) limit the search to part of REGIONS. Needs a built tree (build/GQQE78/asm from
`ninja`). Only code that no unit in splits.txt owns yet is considered, so it can be re-run after
splitting by hand.

Model (MWCC GC/2.x; checked against GameMonkey here and Super Mario Sunshine's 378 game files,
and against the compiler's own source, doldecomp/mweppc):
  .text of a TU:   [functions in source order][deferred inline/template functions][__sinit_<file>]
                   [functions the __sinit first needs (global objects' destructors)][thunks]
                   (frontend/CParser.c cparser(), CInline_Finish, CClass_GenThunks)
  .sdata2/.rodata: compiler constants (floats, doubles, the int-to-float constant) and the string
                   pool are TU-local, de-duplicated within a TU only, laid out in order of first
                   use and in link order like .text.
So:
  - a cut is *valid* only if every TU-local constant used before it lies below every one used
    after it (never wrong on Sunshine);
  - two copies of the same constant value (or string) need a cut between their users (*forced*);
  - a TU ends after the functions its earlier functions use (deferred functions, thunks), which
    places each cut within its forced interval (70% exact on Sunshine, 87% within 2 functions).
Files that share no constant value with a neighbour can't be told apart and come out merged;
split them by hand when decompiling (objdiff shows a wrong boundary as shifted constant pools).
"""
import os
import re
import struct
import sys
from bisect import bisect_right
from collections import defaultdict, Counter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VERSION = 'GQQE78'
ASM = os.path.join(ROOT, 'build', VERSION, 'asm')
SECTIONS = ('.text', '.ctors', '.rodata', '.data', '.bss', '.sdata', '.sbss', '.sdata2', '.sbss2')
DATA_SECTIONS = ('.rodata', '.data', '.bss', '.sdata', '.sbss', '.sdata2', '.sbss2')
LOCAL = ('.sdata2', '.rodata')   # sections holding TU-local constants
FAR = 150                        # no TU has more functions than this

# THQ Studio Australia's code (.text ranges, in link order) and the directory its units go to;
# GameMonkey sits between the two parts
REGIONS = [
    ((0x800056A0, 0x80074990), 'engine'),
    ((0x80091848, 0x800A61E8), 'engine'),
    ((0x800A61E8, 0x802BD33C), 'game'),
]

# ---------------------------------------------------------------- inputs
syms = {}        # name -> (section, addr, size)
funcs = []
objs = defaultdict(list)  # section -> [(addr, size, name)]
for line in open(os.path.join(ROOT, 'config', VERSION, 'symbols.txt')):
    m = re.match(r'(\S+) = (\.?\w+):0x([0-9A-F]+); //(.*)', line)
    if not m:
        continue
    name, sec, a, rest = m.group(1), m.group(2), int(m.group(3), 16), m.group(4)
    sz = re.search(r'size:0x([0-9A-F]+)', rest)
    sz = int(sz.group(1), 16) if sz else 0
    syms[name] = (sec, a, sz)
    if 'type:function' in rest:
        funcs.append((a, sz, name))
    elif 'type:label' not in rest:
        objs[sec].append((a, sz, name))
funcs.sort()
for s in objs:
    objs[s].sort()

# existing splits (to know what is already owned)
split_units = []
cur = None
for line in open(os.path.join(ROOT, 'config', VERSION, 'splits.txt')):
    m = re.match(r'^(\S.*):\s*$', line)
    if m and not line.startswith('Sections'):
        cur = m.group(1)
        continue
    m = re.match(r'^\s+(\S+)\s+start:0x([0-9A-F]+) end:0x([0-9A-F]+)', line)
    if m and cur:
        split_units.append((cur, m.group(1), int(m.group(2), 16), int(m.group(3), 16)))


def owned(sec, a):
    return any(s == sec and lo <= a < hi for _, s, lo, hi in split_units)


def owned_between(sec, a, b):
    return any(s == sec and lo < b and hi > a for _, s, lo, hi in split_units)


# references from code (asm) and from data (.4byte in data objects)
code_refs = defaultdict(set)   # func name -> symbols
calls = defaultdict(list)
data_refs = defaultdict(set)   # data obj name -> symbols
for dirpath, _, files in os.walk(ASM):
    for fn in files:
        if not fn.endswith('.s'):
            continue
        cur = None
        kind = None
        for line in open(os.path.join(dirpath, fn), encoding='utf-8', errors='replace'):
            if line.startswith('.fn '):
                cur, kind = line.split()[1].rstrip(','), 'f'
                continue
            if line.startswith('.obj '):
                cur, kind = line.split()[1].rstrip(','), 'o'
                continue
            if line.startswith('.endfn') or line.startswith('.endobj'):
                cur = None
                continue
            if cur is None:
                continue
            if kind == 'f' and line.startswith('/*'):
                ins = line.split('*/', 1)[1].strip()
                for r in re.finditer(r'([A-Za-z_$@][\w.$@]*)(?:[+-]0x[0-9A-Fa-f]+)?@(ha|h|l|sda21)', ins):
                    code_refs[cur].add(r.group(1))
                m = re.match(r'(bl?)\s+([A-Za-z_$@][\w.$@]*)$', ins)
                if m and not m.group(2).startswith('.L'):
                    calls[cur].append(m.group(2))
                    code_refs[cur].add(m.group(2))
            elif kind == 'o':
                m = re.match(r'\s*\.4byte\s+([A-Za-z_$@][\w.$@]*)', line)
                if m:
                    data_refs[cur].add(m.group(1))

dol = open(os.path.join(ROOT, 'orig', VERSION, 'sys', 'main.dol'), 'rb').read()
offs = struct.unpack_from('>18I', dol, 0)
addrs = struct.unpack_from('>18I', dol, 0x48)
sizes = struct.unpack_from('>18I', dol, 0x90)


def rd(a, n):
    for i in range(18):
        if sizes[i] and addrs[i] <= a < addrs[i] + sizes[i]:
            o = offs[i] + a - addrs[i]
            return dol[o:o + n]
    return None


# static initialisers: the .ctors entries
SINIT = set()
_ct = syms.get('_ctors')
if _ct:
    a = _ct[1]
    while True:
        w, = struct.unpack('>I', rd(a, 4))
        if not w:
            break
        SINIT.add(w)
        a += 4
CTOR_SLOT = {}  # sinit address -> its .ctors entry address
if _ct:
    a = _ct[1]
    while True:
        w, = struct.unpack('>I', rd(a, 4))
        if not w:
            break
        CTOR_SLOT[w] = a
        a += 4


def obj_at(sec, a):
    """the data object (address, size) holding address a"""
    lst = objs.get(sec, [])
    i = bisect_right(lst, (a, 1 << 40, '')) - 1
    if i >= 0 and lst[i][0] <= a < lst[i][0] + max(lst[i][1], 1):
        return lst[i][0], lst[i][1]
    return a, 0


def const_value(sec, a):
    """what makes two constants copies of each other: an .sdata2 value, or a .rodata string"""
    a, sz = obj_at(sec, a)
    if sec == '.sdata2':
        return (sz, rd(a, sz or 4))
    b = rd(a, 256) or b''
    e = b.find(b'\0')
    if e >= 3 and all(32 <= c < 127 or c in (9, 10) for c in b[:e]):
        return ('s', b[:e])
    return None


def is_thunk(f):
    """`addi r3, r3, -N; b target`: a multiple-inheritance this-adjusting thunk"""
    a, sz, _ = f
    if sz != 8:
        return False
    w = struct.unpack('>2I', rd(a, 8))
    return (w[0] >> 26) == 14 and (w[1] >> 26) == 18


# ---------------------------------------------------------------- text TUs
class TU:
    def __init__(self, funcs_):
        self.funcs = funcs_          # [(addr, size, name)]
        self.ranges = {}             # section -> (start, end)
        self.name = None
        self.region = None
        self.known = []

    @property
    def start(self):
        return self.funcs[0][0]

    @property
    def end(self):
        return self.funcs[-1][0] + self.funcs[-1][1]


def detect_region(text, lo_hi=None):
    """Cuts the functions in one .text range into TUs. Returns [TU]."""
    lo, hi = text
    if lo_hi:
        lo, hi = max(lo, lo_hi[0]), min(hi, lo_hi[1])
    fl = [f for f in funcs if lo <= f[0] < hi and not owned('.text', f[0])]
    N = len(fl)
    if not N:
        return []
    index = {f[2]: i for i, f in enumerate(fl)}
    callers = defaultdict(set)       # i -> functions (indices) that reference it
    for i, f in enumerate(fl):
        for r in code_refs.get(f[2], ()):
            j = index.get(r)
            if j is not None and j != i:
                callers[j].add(i)
    # TU-local constants each function uses
    loc = []
    for a, s, n in fl:
        r = defaultdict(set)
        for ref in code_refs.get(n, ()):
            sy = syms.get(ref)
            if sy and sy[0] in LOCAL:
                r[sy[0]].add(obj_at(sy[0], sy[1])[0])
        loc.append(r)
    sinit = [i for i, f in enumerate(fl) if f[0] in SINIT]
    # constants used on both sides of a static initialiser are shared, not TU-local
    users = defaultdict(set)
    for i, r in enumerate(loc):
        for sec in LOCAL:
            for x in r[sec]:
                users[(sec, x)].add(i)
    for (sec, x), us in users.items():
        if any(min(us) <= s < max(us) for s in sinit):
            for i in us:
                loc[i][sec].discard(x)
    # ... and so are constants that block cuts far from all their users
    for sec in LOCAL:
        su = defaultdict(set)
        for i, r in enumerate(loc):
            for x in r[sec]:
                su[x].add(i)
        while True:
            far = Counter()
            for c, pa, sa in _blocked(loc, sec, N):
                for x in (pa, sa):
                    if c < min(su[x]) - FAR or c > max(su[x]) + FAR:
                        far[x] += 1
            if not far:
                break
            x = far.most_common(1)[0][0]
            for i in su.pop(x):
                loc[i][sec].discard(x)
    ok = [True] * (N + 1)
    for sec in LOCAL:
        for c, _, _ in _blocked(loc, sec, N):
            ok[c] = False
    # forced: two copies of one value need a cut between their users
    users = defaultdict(set)
    for i, r in enumerate(loc):
        for sec in LOCAL:
            for x in r[sec]:
                users[(sec, x)].add(i)
    byval = defaultdict(list)
    for (sec, x), us in users.items():
        v = const_value(sec, x)
        if v is not None:
            byval[(sec, v)].append((x, min(us), max(us)))
    intervals = []
    for lst in byval.values():
        lst.sort()
        for (_, _, h1), (_, l2, _) in zip(lst, lst[1:]):
            if h1 + 1 <= l2 and any(ok[c] for c in range(h1 + 1, l2 + 1)):
                intervals.append((h1 + 1, l2))
    # a static initialiser ends its TU, after the functions it first needs and the thunks
    for s in sinit:
        c = s + 1
        while c < N and (any(s - FAR <= i <= s for i in callers[c]) or is_thunk(fl[c])):
            c += 1
        if c < N:
            intervals.append((c, c))

    def place(l, r):
        cands = [c for c in range(l, r + 1) if ok[c]]
        if not cands:
            return None
        c = l
        while c < r and (any(l - FAR <= i < c for i in callers[c]) or is_thunk(fl[c])):
            c += 1
        return min(cands, key=lambda x: (abs(x - c), x))

    cuts = set()
    for l, r in sorted(intervals, key=lambda x: x[1]):
        if any(l <= c <= r for c in cuts):
            continue
        c = place(l, r)
        if c:
            cuts.add(c)
    bounds = [0] + sorted(cuts) + [N]
    tus = []
    for a, b in zip(bounds, bounds[1:]):
        if b > a:
            tus.append(TU(fl[a:b]))
    return tus


def _blocked(loc, sec, N):
    """cuts some constant of sec forbids: (cut, prefix-max object, suffix-min object)"""
    pm = [None] * (N + 1)
    mx = -1
    for i in range(N):
        if loc[i][sec]:
            mx = max(mx, max(loc[i][sec]))
        pm[i + 1] = mx
    sm = [None] * (N + 1)
    mn = 1 << 40
    for i in range(N - 1, -1, -1):
        if loc[i][sec]:
            mn = min(mn, min(loc[i][sec]))
        sm[i] = mn
    return [(c, pm[c], sm[c]) for c in range(1, N) if not pm[c] < sm[c]]


# ---------------------------------------------------------------- data DP
def assign_data(tus):
    """Gives each TU its data: per section, objects in address order go to TUs in .text order,
    each to the TU that references it most (one monotone DP over the section)."""
    fn_tu = {}
    for k, t in enumerate(tus):
        for a, s, n in t.funcs:
            fn_tu[n] = k
            if a in CTOR_SLOT:
                t.ranges['.ctors'] = (CTOR_SLOT[a], CTOR_SLOT[a] + 4)
    lo_all = min(t.start for t in tus)
    hi_all = max(t.end for t in tus)
    for sec in DATA_SECTIONS:
        ol = [o for o in objs.get(sec, ()) if not owned(sec, o[0])]
        if not ol:
            continue
        ref_by = defaultdict(Counter)
        for fname, refs in code_refs.items():
            k = fn_tu.get(fname)
            if k is None:
                continue
            for r in refs:
                ref_by[r][k] += 1
        for oname, refs in data_refs.items():
            for r in refs:
                k = fn_tu.get(r)
                if k is not None:
                    ref_by[oname][k] += 2
        # objects referenced only by other code than these TUs' belong to someone else
        other = set()
        for fname, refs in code_refs.items():
            if fname in fn_tu or fname not in syms:
                continue
            if lo_all <= syms[fname][1] < hi_all:
                continue
            other.update(refs)
        runs = []
        run = []
        for o in ol:
            if run and run[-1][0] + run[-1][1] != o[0] and owned_between(sec, run[-1][0], o[0]):
                runs.append(run)
                run = []
            run.append(o)
        if run:
            runs.append(run)
        # A run may only hold data of TUs whose code lies between the code of the units bordering
        # the run in this section (one consistent link order).
        unit_text = {}
        for u, s, ulo, uhi in split_units:
            if s == '.text':
                unit_text[u] = ulo

        def window(run):
            a0, a1 = run[0][0], run[-1][0] + run[-1][1]
            before = [(uhi, u) for u, s, ulo, uhi in split_units if s == sec and uhi <= a0 and u in unit_text]
            after = [(ulo, u) for u, s, ulo, uhi in split_units if s == sec and ulo >= a1 and u in unit_text]
            return (unit_text[max(before)[1]] if before else None,
                    unit_text[min(after)[1]] if after else None)

        trimmed = []
        for run in runs:
            lo_t, hi_t = window(run)
            allowed = [(lo_t is None or t.start > lo_t) and (hi_t is None or t.start < hi_t) for t in tus]
            sc = [Counter({k: v for k, v in ref_by.get(n, Counter()).items() if allowed[k]})
                  for a, s, n in run]
            idx = [i for i, c in enumerate(sc) if c]
            if idx:
                trimmed.append((run[idx[0]:idx[-1] + 1], sc[idx[0]:idx[-1] + 1], allowed))
        if not trimmed:
            continue
        n_t = len(tus)
        NEG = float('-inf')
        best = [0.0] * n_t
        back = []
        for r, (run, sc, allowed) in enumerate(trimmed):
            for j, c in enumerate(sc):
                strict = (j == 0 and r > 0)
                pm, pmi = [], []
                m, mi = NEG, 0
                for i in range(n_t):
                    if strict:
                        pm.append(m)
                        pmi.append(mi)
                        if best[i] > m:
                            m, mi = best[i], i
                    else:
                        if best[i] > m:
                            m, mi = best[i], i
                        pm.append(m)
                        pmi.append(mi)
                if r == 0 and j == 0:
                    pm = [0.0] * n_t
                    pmi = list(range(n_t))
                best = [pm[i] + c.get(i, 0) if pm[i] != NEG and allowed[i] else NEG
                        for i in range(n_t)]
                back.append(pmi)
        i = max(range(n_t), key=lambda x: best[x])
        flat = [o for run, sc, al in trimmed for o in run]
        flat_sc = [c for run, sc, al in trimmed for c in sc]
        choice = [0] * len(flat)
        for j in range(len(flat) - 1, -1, -1):
            choice[j] = i
            i = back[j][i]
        for (a, s, n), k, c in zip(flat, choice, flat_sc):
            if not c.get(k) and n in other:
                continue  # someone else's object between ours
            t = tus[k]
            lo_, hi_ = t.ranges.get(sec, (a, a + s))
            t.ranges[sec] = (min(lo_, a), max(hi_, a + s))


# ---------------------------------------------------------------- names
def name_tus(tus):
    """No source paths survive in the DOL: units are named <dir>/unk_<text start>.cpp until their
    real names are known."""
    for t in tus:
        t.name = '%s/unk_%08X.cpp' % (t.region or 'game', t.start)


def detect(lo_hi=None):
    tus = []
    for text, d in REGIONS:
        rt = detect_region(text, lo_hi)
        for t in rt:
            t.region = d
            t.ranges['.text'] = (t.start, t.end)
        tus += rt
    if tus:
        assign_data(tus)
        name_tus(tus)
    return tus


def main():
    lo_hi = (int(sys.argv[1], 16), int(sys.argv[2], 16)) if len(sys.argv) > 2 else None
    tus = detect(lo_hi)
    print(len(tus), 'TUs')
    for t in tus:
        print('%-30s %08X-%08X %4d funcs %s' % (t.name, t.start, t.end, len(t.funcs),
              ' '.join('%s:%X-%X' % (s[1:], *t.ranges[s]) for s in SECTIONS if s in t.ranges and s != '.text')))


if __name__ == '__main__':
    main()
