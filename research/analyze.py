#!/usr/bin/env python3
"""Scan subc -E output of the sweep corpus and collect declaration-syntax statistics."""
import re, sys, os, json, pickle
from collections import defaultdict, Counter
from multiprocessing import Pool

TOKRE = re.compile(r'''
 (?P<ws>[ \t\r\f\v]+)
|(?P<str>(?:u8|u|U|L)?"(?:[^"\\\n]|\\.)*")
|(?P<chr>(?:u|U|L)?'(?:[^'\\\n]|\\.)*')
|(?P<num>\.?[0-9](?:[eEpP][+-]|[0-9A-Za-z_.])*)
|(?P<id>[A-Za-z_$][A-Za-z0-9_$]*)
|(?P<punct>\.\.\.|<<=|>>=|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||\*=|/=|%=|\+=|-=|&=|\^=|\|=|\#\#|[\[\](){}.&*+\-~!/%<>^|?:;=,\#])
|(?P<other>.)
''', re.X)


class Tok:
    __slots__ = ('k', 't', 'f', 'l', 'c')

    def __init__(self, k, t, f, l, c):
        self.k, self.t, self.f, self.l, self.c = k, t, f, l, c

    def __repr__(self):
        return f'{self.t}@{self.f}:{self.l}'


EOF_TOK = Tok('eof', '<eof>', '?', 0, 0)
MARK = re.compile(r'^#\s*(\d+)(?:\s+"((?:[^"\\]|\\.)*)")?')


def tokenize(text):
    toks, pragmas = [], []
    f, ln = '?', 1
    for line in text.split('\n'):
        s = line.lstrip()
        if s.startswith('#'):
            m = MARK.match(s)
            if m:
                ln = int(m.group(1))
                if m.group(2) is not None:
                    f = m.group(2)
                continue
            if s.startswith('#pragma'):
                pragmas.append((len(toks), s, f, ln))
                ln += 1
                continue
        for m in TOKRE.finditer(line):
            k = m.lastgroup
            if k == 'ws':
                continue
            toks.append(Tok(k, m.group(), f, ln, m.start() + 1))
        ln += 1
    return toks, pragmas


STORAGE = {'typedef', 'extern', 'static', '_Thread_local', '__thread', 'auto', 'register'}
QUALS = {'const', 'volatile', 'restrict', '__const', '__const__', '__volatile', '__volatile__',
         '__restrict', '__restrict__'}
FUNCSPEC = {'inline', '__inline', '__inline__', '_Noreturn'}
INTSPEC = {'char', 'short', 'int', 'long', 'signed', 'unsigned', '__signed', '__signed__', '_Bool',
           '__int128', '__int128_t', '__uint128_t'}
FLTSPEC = {'float', 'double', '_Complex', '__complex__', '__complex', '_Imaginary', '_Float16',
           '__float128', '__bf16', '__fp16', '_Decimal32', '_Decimal64', '_Decimal128', '__float80',
           '__ibm128'}
TYPESPEC = INTSPEC | FLTSPEC | {'void', '__builtin_va_list'}
ATTRKW = {'__attribute__', '__attribute'}
ASMKW = {'asm', '__asm', '__asm__'}
TYPEOFKW = {'typeof', '__typeof__', '__typeof'}
ALIGNOFKW = {'_Alignof', '__alignof__', '__alignof', 'alignof'}
EXTKW = '__extension__'
TAGKW = {'struct', 'union', 'enum'}
SPECSTART = STORAGE | QUALS | FUNCSPEC | TYPESPEC | ATTRKW | TYPEOFKW | TAGKW | {
    '_Alignas', '_Atomic', EXTKW}

KEYWORDS = (STORAGE | QUALS | FUNCSPEC | TYPESPEC | ATTRKW | ASMKW | TYPEOFKW | ALIGNOFKW | TAGKW |
            {'_Alignas', '_Atomic', EXTKW, 'sizeof', '_Static_assert', '_Generic', 'case',
             'default', 'if', 'else', 'switch', 'while', 'do', 'for', 'goto', 'continue', 'break',
             'return', '__label__', '__auto_type', '__builtin_offsetof', '__builtin_va_arg',
             '__builtin_types_compatible_p', '__real__', '__imag__', '__real', '__imag',
             '_Pragma', '__func__', '__FUNCTION__', '__PRETTY_FUNCTION__', '_Float32', '_Float64',
             '_Float128', '_Float32x', '_Float64x', '_Float128x', 'static_assert', 'bool',
             'thread_local', 'noreturn', 'alignas', 'restrict'})

LAYOUT_ATTRS = {'aligned', 'packed', 'mode', 'vector_size', 'ext_vector_type', 'transparent_union',
                'may_alias', 'ms_struct', 'gcc_struct', 'designated_init', 'warn_if_not_aligned',
                'scalar_storage_order', 'nonstring'}


class ParseError(Exception):
    pass


def norm_attr(n):
    if n.startswith('__') and n.endswith('__') and len(n) > 4:
        return n[2:-2]
    return n


class Stats:
    def __init__(self):
        self.ev = defaultdict(dict)       # cat -> {poskey: example}
        self.cnt = Counter()              # cat -> raw count (with duplicates per header)
        self.misc = {}

    def rec(self, cat, tok, ex=''):
        key = (tok.f, tok.l, tok.c)
        d = self.ev[cat]
        if key not in d:
            d[key] = ex
        self.cnt[cat] += 1


def short(f):
    for p, r in (('/home/tmikov/work/subc/cmake-build-debug/lib/subc/include/', 'subc/'),
                 ('/usr/aarch64-linux-gnu/include/', ''), ('/usr/include/x86_64-linux-gnu/', ''),
                 ('/usr/include/', ''), ('/usr/local/include/', 'local/')):
        if f.startswith(p):
            return r + f[len(p):]
    return f


def tokstr(toks, a, b, maxlen=110):
    s = ''
    prev = None
    for t in toks[a:b]:
        if prev is not None and (prev.k in ('id', 'num') and t.k in ('id', 'num', 'str', 'chr')):
            s += ' '
        elif prev is not None and t.t in ('{', '}') or (prev is not None and prev.t in (',', ';', '{', '}')):
            s += ' '
        s += t.t
        prev = t
        if len(s) > maxlen:
            return s[:maxlen] + '...'
    return s


# ------------------------------------------------------------------------------------------
# Expression nodes: tuples (kind, ...). Classification is done by walk().

class Parser:
    def __init__(self, toks, stats):
        self.toks = toks
        self.n = len(toks)
        self.i = 0
        self.S = stats
        self.typedefs = {'__builtin_va_list': 'va_list', '__int128_t': 'int', '__uint128_t': 'int'}
        self.enumerators = set()
        self.enum_vals = {}
        self.fam_tags = set()
        self.typedef_tag = {}
        self.typedef_int = {'__int128_t': (128, False), '__uint128_t': (128, True)}
        self.objects = set()
        self.body_ranges = []
        self.struct_ranges = []
        self.param_scopes = []
        self.decl_depth = []
        self.cur_owner = 'file'
        self.max_paren_nest = (0, None)
        self.max_decl_nest = (0, None)
        self.inline_defs = []

    # token helpers
    def peek(self, k=0):
        j = self.i + k
        return self.toks[j] if j < self.n else EOF_TOK

    def next(self):
        t = self.peek()
        self.i += 1
        return t

    def at(self, s):
        return self.peek().t == s and self.peek().k != 'str'

    def accept(self, s):
        if self.at(s):
            self.i += 1
            return True
        return False

    def expect(self, s):
        t = self.next()
        if t.t != s:
            raise ParseError(f'expected {s!r} got {t.t!r} at {short(t.f)}:{t.l}')
        return t

    def is_typedef_name(self, t):
        return t.k == 'id' and t.t in self.typedefs

    def starts_type(self, t):
        if t.k != 'id':
            return False
        if t.t in SPECSTART and t.t != EXTKW:
            return True
        return t.t in self.typedefs

    # ---------------------------------------------------------------------------------- attrs
    def attributes(self, pos):
        """Parse any number of attribute specifiers and asm labels? no: attributes only."""
        got = []
        while self.peek().t in ATTRKW:
            at = self.next()
            self.S.rec('kw:' + at.t, at)
            self.expect('(')
            self.expect('(')
            while not self.at(')'):
                if self.accept(','):
                    continue
                nt = self.next()
                if nt.k != 'id':
                    raise ParseError(f'bad attribute name {nt.t}')
                name = nt.t
                shape = ''
                if self.at('('):
                    self.next()
                    parts = []
                    first = True
                    while not self.at(')'):
                        if self.accept(','):
                            first = False
                            continue
                        t = self.peek()
                        nxt = self.peek(1)
                        if t.k == 'id' and nxt.t in (',', ')') and t.t not in self.enumerators \
                                and not (t.t in self.objects):
                            self.next()
                            parts.append('ident')
                        else:
                            e = self.assign_expr()
                            ctx = 'attr:' + norm_attr(name)
                            info = self.record_expr(e, ctx, t)
                            parts.append(info['shape'])
                        first = False
                    self.expect(')')
                    shape = '(' + ','.join(parts) + ')'
                nn = norm_attr(name)
                self.S.rec(f'attr|{nn}|{pos}', nt, name + shape)
                self.S.rec(f'attrshape|{nn}|{shape}', nt, name + shape)
                self.S.rec(f'attrspell|{name}', nt)
                got.append(nn)
            self.expect(')')
            self.expect(')')
        return got

    def asm_label(self, owner):
        if self.peek().t in ASMKW:
            t = self.next()
            self.expect('(')
            s = self.next()
            if s.k != 'str':
                raise ParseError('asm label not string')
            while self.peek().k == 'str':
                self.next()
            self.expect(')')
            self.S.rec(f'asmlabel|{t.t}|{owner}', t, s.t)
            return True
        return False

    # ---------------------------------------------------------------------------- specifiers
    def decl_specs(self, owner, required=True):
        info = {'storage': set(), 'typespec': [], 'cat': None, 'inline': False, 'noreturn': False,
                'attrs': [], 'tag': None, 'tagdef': False, 'quals': set(), 'start': self.peek()}
        seen_type = False
        nspec = 0
        while True:
            t = self.peek()
            if t.k != 'id':
                break
            w = t.t
            if w in ATTRKW:
                pos = f'{owner}:spec-lead' if nspec == 0 else f'{owner}:spec-after'
                info['attrs'] += self.attributes(pos)
                continue
            if w == EXTKW:
                self.next()
                self.S.rec(f'ext|{owner}:in-specs', t)
                continue
            if w in STORAGE:
                self.next()
                info['storage'].add(w)
                self.S.rec('kw:' + w, t)
            elif w in QUALS:
                self.next()
                info['quals'].add(w)
                self.S.rec('kw:' + w, t)
            elif w == '_Atomic':
                self.next()
                self.S.rec('kw:_Atomic', t)
                if self.at('('):
                    self.next()
                    ti = self.type_name('atomic')
                    self.expect(')')
                    seen_type = True
                    info['cat'] = ti['cat']
            elif w in FUNCSPEC:
                self.next()
                self.S.rec('kw:' + w, t)
                if w == '_Noreturn':
                    info['noreturn'] = True
                else:
                    info['inline'] = True
            elif w == '_Alignas':
                self.next()
                self.S.rec('kw:_Alignas', t)
                self.S.rec(f'alignas|{owner}', t)
                self.expect('(')
                if self.starts_type(self.peek()):
                    self.type_name('alignas')
                    self.S.rec('alignas-type', t)
                else:
                    e = self.cond_expr()
                    self.record_expr(e, 'alignas', t)
                self.expect(')')
            elif w in TYPESPEC:
                self.next()
                self.S.rec('kw:' + w, t)
                info['typespec'].append(w)
                seen_type = True
                if w in FLTSPEC:
                    info['cat'] = 'float'
                elif w == 'void':
                    info['cat'] = 'void'
                elif w == '__builtin_va_list':
                    info['cat'] = 'va_list'
                    self.S.rec(f'va_list|{owner}', t)
                elif info['cat'] != 'float':
                    info['cat'] = 'int'
                if w in ('__int128_t', '__uint128_t'):
                    pass
            elif w in TAGKW:
                self.tag_spec(info, owner)
                seen_type = True
            elif w in TYPEOFKW:
                self.next()
                self.S.rec('kw:' + w, t)
                self.expect('(')
                if self.starts_type(self.peek()):
                    ti = self.type_name('typeof')
                    self.S.rec(f'typeof|type|{owner}', t, tokstr(self.toks, self.i - 6, self.i + 1))
                    info['cat'] = ti['cat']
                else:
                    e = self.expr()
                    self.record_expr(e, 'typeof', t)
                    self.S.rec(f'typeof|expr|{owner}', t)
                    info['cat'] = 'typeof-expr'
                self.expect(')')
                seen_type = True
            elif w in self.typedefs and not seen_type:
                self.next()
                info['cat'] = self.typedefs[w]
                info['typespec'].append('typedef:' + w)
                seen_type = True
                if w in ('__int128_t', '__uint128_t', '__builtin_va_list'):
                    self.S.rec('kw:' + w, t)
                    if w == '__builtin_va_list':
                        self.S.rec(f'va_list|{owner}', t)
            else:
                break
            nspec += 1
        info['int'] = None
        if info['cat'] == 'int':
            ts = info['typespec']
            uns = 'unsigned' in ts
            if any(x.startswith('typedef:') for x in ts):
                info['int'] = self.typedef_int.get([x for x in ts if x.startswith('typedef:')][0][8:])
            elif info['tag'] and info['tag'][0] == 'enum':
                info['int'] = (32, False)
            elif '__int128' in ts:
                info['int'] = (128, uns)
            elif 'char' in ts:
                info['int'] = (8, uns)
            elif 'short' in ts:
                info['int'] = (16, uns)
            elif 'long' in ts:
                info['int'] = (64, uns)
            elif '_Bool' in ts:
                info['int'] = (1, True)
            else:
                info['int'] = (32, uns)
        if not seen_type and nspec == 0 and required:
            raise ParseError(f'no specifiers at {self.peek()!r}')
        if not seen_type and nspec:
            if info['storage'] or info['quals'] or info['inline']:
                self.S.rec('implicit-int', info['start'], tokstr(self.toks, self.i - 3, self.i + 3))
            info['cat'] = info['cat'] or 'int'
        return info

    def tag_spec(self, info, owner):
        kw = self.next()
        self.S.rec('kw:' + kw.t, kw)
        if self.peek().t in ATTRKW:
            info['attrs'] += self.attributes(f'after-{kw.t}-keyword')
        tag = None
        if self.peek().k == 'id' and self.peek().t not in ATTRKW:
            tag = self.next().t
        info['tag'] = (kw.t, tag)
        if self.at('{'):
            self.S.rec(f'tagdef|{kw.t}|{owner}|' + ('named' if tag else 'anon'), kw)
        else:
            self.S.rec(f'tagref|{kw.t}|{owner}', kw)
        info['cat'] = 'int' if kw.t == 'enum' else 'record'
        if self.at('{'):
            info['tagdef'] = True
            ob = self.next()
            start = self.i
            if kw.t == 'enum':
                self.cur_fam = False
                self.enum_body(kw)
            else:
                self.record_body(kw, tag)
            cb = self.expect('}')
            self.struct_ranges.append((start, self.i))
            if self.peek().t in ATTRKW:
                info['attrs'] += self.attributes(f'after-{kw.t}-body')
        elif tag is None:
            raise ParseError('tag without name or body')

    def enum_body(self, kw):
        n = 0
        prev = (-1, 32, False)
        vals = []
        while not self.at('}'):
            t = self.next()
            if t.k != 'id':
                raise ParseError(f'bad enumerator {t.t}')
            self.enumerators.add(t.t)
            self.S.rec('enumerator', t)
            n += 1
            if self.peek().t in ATTRKW:
                self.attributes('enumerator')
            if self.accept('='):
                et = self.peek()
                e = self.cond_expr()
                self.record_expr(e, 'enum-value', et)
                try:
                    val = ev_int(e, self)
                except Exception:
                    val = None
            else:
                val = None if prev is None else (prev[0] + 1, prev[1], prev[2])
                if prev is not None and prev[0] + 1 > 0x7fffffff and prev[0] <= 0x7fffffff:
                    self.S.rec('enum-implicit-overflow-int', t, t.t)
            prev = val
            if val is None:
                self.S.rec('enum-value-unevaluated', t, t.t)
            else:
                self.enum_vals[t.t] = val
                vals.append((val, t))
            if not self.accept(','):
                break
            elif self.at('}'):
                self.S.rec('enum-trailing-comma', t)
        if n == 0:
            self.S.rec('enum-empty', kw)
        big = [(v, t) for (v, t) in vals if not (-2**31 <= v[0] <= 2**31 - 1)]
        if big:
            mx = max(v[0] for v, t in vals)
            mn = min(v[0] for v, t in vals)
            if mn >= 0 and mx <= 2**32 - 1:
                k = 'fits-unsigned-int'
            elif -2**63 <= mn and mx <= 2**63 - 1:
                k = 'needs-long'
            elif mn >= 0 and mx <= 2**64 - 1:
                k = 'needs-unsigned-long'
            else:
                k = 'needs-more'
            v, t = big[0]
            self.S.rec(f'enum-beyond-int|{k}', t, f'{t.t} = {v[0]:#x} ({len(big)} of {len(vals)} enumerators; min {mn}, max {mx:#x})')

    def record_body(self, kw, tag):
        if self.at('}'):
            self.S.rec(f'empty-{kw.t}', kw, f'{kw.t} {tag or "<anon>"} {{}}')
            self.cur_fam = False
            return
        last_flex = None
        members = 0
        fam_members = False
        while not self.at('}'):
            t = self.peek()
            if t.t == ';':
                self.next()
                self.S.rec('extra-semi-in-record', t)
                continue
            if t.t == '_Static_assert':
                self.static_assert('member')
                continue
            ext = False
            while self.peek().t == EXTKW:
                self.S.rec('ext|member:lead', self.next())
                ext = True
            if self.peek().t == '_Static_assert':
                self.static_assert('member')
                continue
            if self.peek().t == '#pragma':
                pass
            specs = self.decl_specs('member')
            if self.at(';'):
                self.next()
                if specs['tag'] and specs['tag'][0] in ('struct', 'union'):
                    if specs['tagdef'] and specs['tag'][1] is None:
                        self.S.rec(f'anon-{specs["tag"][0]}-member', t,
                                   f'{"__extension__ " if ext else ""}anonymous {specs["tag"][0]}')
                    else:
                        self.S.rec('tagged-anon-member(ms-ext)', t, str(specs['tag']))
                else:
                    self.S.rec('member-decl-without-declarator', t)
                members += 1
                last_flex = None
                continue
            while True:
                last_flex = None
                if self.at(':'):
                    ct = self.next()
                    e = self.cond_expr()
                    self.record_expr(e, 'bitfield-width', ct)
                    self.S.rec('bitfield-unnamed', ct, tokstr(self.toks, self.i - 4, self.i))
                    d = None
                else:
                    mstart = self.i
                    d = self.declarator('member', False)
                    self.classify_declarator(d, 'member', mstart)
                    self.S.rec('member-declarator', d['tok'])
                    if not d['chain'] or d['chain'][0].startswith('array'):
                        ft = specs['tag']
                        if specs['tagdef'] and getattr(self, 'cur_fam', False) and ft and ft[0] == 'struct':
                            fam = True
                        else:
                            if ft is None:
                                tn = [x[8:] for x in specs['typespec'] if x.startswith('typedef:')]
                                ft = self.typedef_tag.get(tn[0]) if tn else None
                            fam = ft in self.fam_tags
                        if fam:
                            self.S.rec(f'member-of-fam-struct-type|in-{kw.t}' + ('|as-array' if d['chain'] else ''), d['tok'], d['name'])
                            fam_members = True
                    if specs['tagdef']:
                        self.S.rec('member-with-nested-tag-def', d['tok'])
                    chain = d['chain']
                    if chain and chain[0] == 'array[]':
                        last_flex = d['tok']
                    if chain and chain[0] == 'array[0]':
                        self.S.rec('zero-length-array', d['tok'], d['name'])
                    if self.at(':'):
                        ct = self.next()
                        e = self.cond_expr()
                        info = self.record_expr(e, 'bitfield-width', ct)
                        self.S.rec('bitfield', ct)
                        if info['shape'] != 'int':
                            self.S.rec('bitfield-width-not-literal', ct,
                                       tokstr(self.toks, self.i - 6, self.i + 1))
                if self.peek().t in ATTRKW:
                    self.attributes('member:after-declarator')
                members += 1
                if not self.accept(','):
                    break
            self.expect(';')
        if last_flex is not None:
            self.S.rec('flexible-array-member', last_flex, last_flex.t)
            self.cur_fam = True
            if tag:
                self.fam_tags.add((kw.t, tag))
        else:
            self.cur_fam = False
        if fam_members:
            self.cur_fam = True
            if tag:
                self.fam_tags.add((kw.t, tag))

    # ------------------------------------------------------------------------------ static assert
    def static_assert(self, owner):
        t = self.next()
        self.S.rec('kw:_Static_assert', t)
        self.S.rec(f'static_assert|{owner}', t)
        self.expect('(')
        ct = self.peek()
        e = self.cond_expr()
        self.record_expr(e, 'static_assert', ct)
        if self.accept(','):
            s = self.next()
            if s.k != 'str':
                raise ParseError('static assert msg')
            while self.peek().k == 'str':
                self.next()
        else:
            self.S.rec('static_assert-no-message', t)
        self.expect(')')
        self.expect(';')

    # -------------------------------------------------------------------------------- declarator
    def declarator(self, owner, abstract, depth=0):
        """Return dict(name, tok, chain, parens, params) where chain lists the derivations
        from the name outwards: 'ptr', 'func', 'func()', 'func-kr', 'array[N]', 'array[]'..."""
        ptrs = 0
        start = self.peek()
        while self.at('*') or self.at('^'):
            pt = self.next()
            if pt.t == '^':
                self.S.rec('block-pointer', pt)
            ptrs += 1
            while True:
                t = self.peek()
                if t.t in QUALS or t.t == '_Atomic':
                    self.next()
                    self.S.rec('kw:' + t.t, t)
                elif t.t in ATTRKW:
                    self.attributes(f'{owner}:pointer-quals')
                elif t.t == EXTKW:
                    self.next()
                else:
                    break
        name, ntok, inner, parens = None, None, None, depth
        params = None
        t = self.peek()
        if t.t == '(' and self.is_nested_declarator(abstract):
            self.next()
            if self.peek().t in ATTRKW:
                self.attributes(f'{owner}:declarator-paren')
            inner = self.declarator(owner, abstract, depth + 1)
            self.expect(')')
            name, ntok = inner['name'], inner['tok']
            parens = inner['parens']
            params = inner['params']
        elif t.k == 'id' and t.t not in ATTRKW and t.t not in ASMKW and not (
                abstract and self.is_typedef_name(t) and owner == 'param-abstract-never'):
            if t.t in KEYWORDS and t.t not in ('_Float32', '_Float64', '_Float128', '_Float32x',
                                                 '_Float64x', '_Float128x', 'bool', 'noreturn',
                                                 'alignas', 'thread_local', 'static_assert'):
                if not abstract:
                    raise ParseError(f'keyword {t.t} as declarator name')
            else:
                self.next()
                name, ntok = t.t, t
        if name is None and not abstract:
            raise ParseError(f'expected declarator at {self.peek()!r}')
        sfx = []
        while True:
            if self.at('['):
                sfx.append(self.array_suffix(owner, name))
            elif self.at('('):
                kind, p = self.param_list(owner, name)
                sfx.append(kind)
                if params is None:
                    params = p
            else:
                break
        chain = (inner['chain'] if inner else []) + sfx + ['ptr'] * ptrs
        if depth == 0:
            if parens > self.max_paren_nest[0]:
                self.max_paren_nest = (parens, start)
        return {'name': name, 'tok': ntok or start, 'chain': chain, 'parens': parens,
                'params': params}

    def is_nested_declarator(self, abstract):
        k = 1
        n = self.peek(k)
        while n.t in ATTRKW:
            # skip __attribute__((...)) to see what follows
            k += 1
            depth = 0
            while True:
                x = self.peek(k)
                if x.k == 'eof':
                    return False
                if x.t == '(':
                    depth += 1
                elif x.t == ')':
                    depth -= 1
                    if depth == 0:
                        k += 1
                        break
                k += 1
            n = self.peek(k)
        if n.k == 'punct':
            if n.t in ('*', '^', '('):
                return True
            if n.t == '[':
                return abstract
            return False
        if n.k == 'id':
            if self.starts_type(n):
                return False
            return True
        return False

    def array_suffix(self, owner, name):
        lb = self.expect('[')
        quals = []
        while True:
            t = self.peek()
            if t.t in QUALS or t.t == 'static' or t.t == '_Atomic':
                self.next()
                quals.append(t.t)
            elif t.t in ATTRKW:
                self.attributes(f'{owner}:array-quals')
            else:
                break
        if quals:
            self.S.rec(f'array-quals|{owner}|{" ".join(quals)}', lb, tokstr(self.toks, self.i - 4, self.i + 4))
        if self.at('*') and self.peek(1).t == ']':
            self.next()
            self.expect(']')
            self.S.rec(f'array-star|{owner}', lb)
            return 'array[*]'
        if self.at(']'):
            self.next()
            return 'array[]'
        et = self.peek()
        e = self.assign_expr()
        info = self.record_expr(e, f'array-bound:{owner}', et)
        self.expect(']')
        if info['names_param']:
            self.S.rec(f'vla-bound-names-param|{owner}', lb, tokstr(self.toks, lb_idx(self, lb) - 6, self.i))
        if e == ('int', '0'):
            return 'array[0]'
        return 'array[N]'

    def param_list(self, owner, fname):
        lp = self.expect('(')
        if self.at(')'):
            self.next()
            return 'func()', None
        if self.at('void') and self.peek(1).t == ')':
            self.next()
            self.next()
            return 'func', []
        t = self.peek()
        if t.k == 'id' and not self.starts_type(t) and t.t not in KEYWORDS and \
                self.peek(1).t in (',', ')'):
            names = []
            while True:
                it = self.next()
                if it.k != 'id':
                    raise ParseError('kr list')
                names.append(it.t)
                if not self.accept(','):
                    break
            self.expect(')')
            return 'func-kr', names
        names = []
        self.param_scopes.append(names)
        variadic = False
        try:
            while True:
                if self.at('...'):
                    self.next()
                    variadic = True
                    break
                pt = self.peek()
                specs = self.decl_specs('param')
                d = self.declarator('param', True)
                if d['name']:
                    names.append(d['name'])
                    self.S.rec('param-named', d['tok'])
                else:
                    self.S.rec('param-abstract', pt, tokstr(self.toks, idx_of(self, pt), self.i, 60))
                ch = d['chain']
                if ch and ch[0].startswith('array'):
                    self.S.rec(f'param-array|{ch[0]}', d['tok'], tokstr(self.toks, idx_of(self, pt), self.i, 80))
                if 'func' in ''.join(ch) and 'ptr' in ch:
                    self.S.rec('param-funcptr', d['tok'], tokstr(self.toks, idx_of(self, pt), self.i, 80))
                elif ch and ch[0].startswith('func'):
                    self.S.rec('param-function-type', d['tok'], tokstr(self.toks, idx_of(self, pt), self.i, 80))
                if self.peek().t in ATTRKW:
                    self.attributes('param:after-declarator')
                if not self.accept(','):
                    break
        finally:
            self.param_scopes.pop()
        self.expect(')')
        if variadic:
            self.S.rec('variadic-prototype', lp, fname or '<abstract>')
        return ('func...' if variadic else 'func'), names

    def type_name(self, ctx):
        specs = self.decl_specs('type-name')
        d = self.declarator('type-name', True)
        cat = specs['cat']
        if d['chain']:
            c0 = d['chain'][0]
            cat = 'ptr' if c0 == 'ptr' else ('array' if c0.startswith('array') else 'func')
        if d['parens']:
            self.S.rec('type-name-nested-abstract', specs['start'])
        return {'cat': cat, 'specs': specs, 'chain': d['chain'], 'int': specs.get('int') if not d['chain'] else None}

    # ------------------------------------------------------------------------- declarations
    def translation_unit(self, errors):
        while self.peek().k != 'eof':
            start = self.i
            try:
                self.external_declaration()
            except ParseError as e:
                errors.append(str(e))
                # resync after next ';' at depth 0 or '}' closing depth
                self.i = start + 1
                depth = 0
                while self.peek().k != 'eof':
                    t = self.next()
                    if t.t in '({[':
                        depth += 1
                    elif t.t in ')}]':
                        depth -= 1
                    elif t.t == ';' and depth <= 0:
                        break
            self.measure_nesting(start, self.i)

    def measure_nesting(self, a, b):
        d = 0
        bd = 0
        best = 0
        bbest = 0
        bodies = [r for r in self.body_ranges if a <= r[0] < b]
        j = a
        while j < b:
            skip = None
            for r in bodies:
                if r[0] == j:
                    skip = r
            if skip:
                j = skip[1]
                continue
            t = self.toks[j]
            if t.k == 'punct':
                if t.t in '([{':
                    d += 1
                    if t.t == '{':
                        bd += 1
                    if d > best:
                        best = d
                        if best > self.max_decl_nest[0]:
                            self.max_decl_nest = (best, t)
                    if bd > bbest:
                        bbest = bd
                elif t.t in ')]}':
                    d -= 1
                    if t.t == '}':
                        bd -= 1
            j += 1
        self.S.misc.setdefault('brace', []).append((bbest, self.toks[a] if a < self.n else None))

    def external_declaration(self):
        t = self.peek()
        if t.t == ';':
            self.next()
            self.S.rec('extra-semi-file-scope', t)
            return
        if t.t == '_Static_assert':
            self.static_assert('file')
            return
        ext = False
        while self.peek().t == EXTKW:
            self.S.rec('ext|file:lead', self.next())
            ext = True
        if self.peek().t in ASMKW:
            at = self.next()
            self.S.rec('file-scope-asm', at)
            self.expect('(')
            while self.peek().k == 'str':
                self.next()
            self.expect(')')
            self.expect(';')
            return
        if self.peek().t == '_Static_assert':
            self.static_assert('file')
            return
        specs = self.decl_specs('file', required=False)
        if self.at(';'):
            self.next()
            if not specs['tag']:
                self.S.rec('empty-declaration-no-tag', t, tokstr(self.toks, idx_of(self, t), self.i))
            else:
                self.S.rec('tag-only-declaration', t)
            return
        if specs['start'] is self.peek():
            self.S.rec('implicit-int-no-specs', t, tokstr(self.toks, self.i, self.i + 8))
        is_typedef = 'typedef' in specs['storage']
        owner = 'typedef' if is_typedef else 'file'
        first = True
        while True:
            dstart = self.i
            d = self.declarator(owner, False)
            chain = d['chain']
            isfunc = bool(chain) and chain[0].startswith('func')
            kind = 'func' if isfunc else 'obj'
            if is_typedef:
                kind = 'typedef'
            self.classify_declarator(d, kind, dstart)
            stc = '+'.join(sorted(specs['storage'] - {'typedef'})) or 'none'
            self.S.rec(f'decl|{kind}|{stc}' + ('|inline' if specs['inline'] else ''), d['tok'], d['name'] or '')
            has_label = self.asm_label(kind)
            if self.peek().t in ATTRKW:
                self.attributes(f'{kind}:after-declarator' + ('-after-asm' if has_label else ''))
            if has_label and self.peek().t in ASMKW:
                raise ParseError('double asm')
            if self.asm_label(kind):
                self.S.rec('asm-after-attr', d['tok'])
                if self.peek().t in ATTRKW:
                    self.attributes(f'{kind}:after-asm')
            if d['name']:
                if is_typedef:
                    cat = specs['cat']
                    if chain:
                        c0 = chain[0]
                        cat = 'ptr' if c0 == 'ptr' else ('array' if c0.startswith('array') else 'func')
                    self.typedefs[d['name']] = cat
                    if not chain and specs['tag']:
                        self.typedef_tag[d['name']] = specs['tag']
                        if specs['tagdef'] and getattr(self, 'cur_fam', False):
                            self.fam_tags.add(('typedef', d['name']))
                            self.typedef_tag[d['name']] = ('typedef', d['name'])
                    elif not chain:
                        tn = [x[8:] for x in specs['typespec'] if x.startswith('typedef:')]
                        if tn and tn[0] in self.typedef_tag:
                            self.typedef_tag[d['name']] = self.typedef_tag[tn[0]]
                    if not chain and specs.get('int'):
                        self.typedef_int[d['name']] = specs['int']
                else:
                    self.typedefs.pop(d['name'], None)
                    self.objects.add(d['name'])
            if isfunc and first and (self.at('{') or (chain[0] == 'func-kr' and self.peek().t not in (';', ',', '='))):
                self.function_definition(specs, d, dstart)
                return
            if self.at('='):
                et = self.next()
                self.initializer(f'init:{kind}', et, specs, d)
            first = False
            if not self.accept(','):
                break
        self.expect(';')

    def classify_declarator(self, d, kind, dstart):
        ch = d['chain']
        tok = d['tok']
        s = ''.join(c + ' ' for c in ch)
        ex = tokstr(self.toks, dstart, self.i, 90)
        if d['parens'] >= 1:
            self.S.rec(f'declarator-parens|{kind}|{d["parens"]}', tok, ex)
        if ch and ch[0] == 'func()':
            self.S.rec(f'kr-unprototyped-decl|{kind}', tok, ex)
        if ch and ch[0] == 'func-kr':
            self.S.rec(f'kr-identifier-list|{kind}', tok, ex)
        if 'func()' in ch[1:]:
            self.S.rec(f'nested-unprototyped|{kind}', tok, ex)
        # function pointer patterns
        for j in range(len(ch) - 1):
            if ch[j] == 'ptr' and ch[j + 1].startswith('func'):
                if j == 0:
                    self.S.rec(f'funcptr|{kind}', tok, ex)
                elif ch[j - 1].startswith('array'):
                    self.S.rec(f'array-of-funcptr|{kind}', tok, ex)
                elif ch[j - 1].startswith('func'):
                    self.S.rec(f'func-returning-funcptr|{kind}', tok, ex)
                else:
                    self.S.rec(f'funcptr-deeper|{kind}', tok, ex)
                break
        if len(ch) >= 2 and ch[0].startswith('array') and ch[1].startswith('array'):
            self.S.rec(f'multidim-array|{kind}', tok, ex)

    def function_definition(self, specs, d, dstart):
        tok = d['tok']
        if d['chain'][0] == 'func-kr':
            self.S.rec('kr-definition', tok, d['name'])
            while not self.at('{'):
                self.decl_specs('kr-param')
                while True:
                    self.declarator('kr-param', False)
                    if not self.accept(','):
                        break
                self.expect(';')
        lb = self.expect('{')
        start = self.i - 1
        depth = 1
        while depth:
            t = self.next()
            if t.k == 'eof':
                raise ParseError('eof in body')
            if t.k == 'punct':
                if t.t == '{':
                    depth += 1
                elif t.t == '}':
                    depth -= 1
        self.body_ranges.append((start, self.i))
        size = self.i - start
        st = 'static' if 'static' in specs['storage'] else ('extern' if 'extern' in specs['storage'] else 'none')
        kind = ('inline' if specs['inline'] else 'non-inline') + '-' + st
        self.S.rec(f'fdef|{kind}', tok, f'{d["name"]}:{size}')
        self.S.misc.setdefault('fdefs', []).append((tok, d['name'], kind, size, specs['attrs']))

    def initializer(self, ctx, et, specs, d):
        if self.at('{'):
            self.S.rec(f'{ctx}:braced', et, tokstr(self.toks, idx_of(self, et) - 4, self.i + 6))
            self.init_list(ctx)
        else:
            t = self.peek()
            e = self.assign_expr()
            self.record_expr(e, ctx, t)

    def init_list(self, ctx):
        self.expect('{')
        while not self.at('}'):
            desig = False
            while self.at('.') or self.at('['):
                if self.accept('.'):
                    self.next()
                else:
                    self.next()
                    t = self.peek()
                    self.record_expr(self.cond_expr(), ctx + ':designator', t)
                    if self.accept('...'):
                        self.S.rec('range-designator', t)
                        self.cond_expr()
                    self.expect(']')
                desig = True
            if self.peek().k == 'id' and self.peek(1).t == ':':
                self.S.rec('old-style-designator', self.next())
                self.next()
            elif desig:
                self.expect('=')
            if self.at('{'):
                self.init_list(ctx)
            else:
                t = self.peek()
                self.record_expr(self.assign_expr(), ctx + ':elem', t)
            if not self.accept(','):
                break
        self.expect('}')

    # ------------------------------------------------------------------------------ expressions
    def expr(self):
        e = self.assign_expr()
        while self.at(','):
            self.next()
            e = ('comma', e, self.assign_expr())
        return e

    ASSIGN = {'=', '*=', '/=', '%=', '+=', '-=', '<<=', '>>=', '&=', '^=', '|='}

    def assign_expr(self):
        e = self.cond_expr()
        if self.peek().t in self.ASSIGN and self.peek().k == 'punct':
            op = self.next().t
            return ('assign', op, e, self.assign_expr())
        return e

    def cond_expr(self):
        c = self.binary(0)
        if self.at('?'):
            self.next()
            if self.at(':'):
                self.next()
                return ('elvis', c, self.cond_expr())
            a = self.expr()
            self.expect(':')
            b = self.cond_expr()
            return ('cond', c, a, b)
        return c

    PREC = [{'||'}, {'&&'}, {'|'}, {'^'}, {'&'}, {'==', '!='}, {'<', '>', '<=', '>='},
            {'<<', '>>'}, {'+', '-'}, {'*', '/', '%'}]

    def binary(self, lvl):
        if lvl == len(self.PREC):
            return self.cast_expr()
        e = self.binary(lvl + 1)
        while self.peek().k == 'punct' and self.peek().t in self.PREC[lvl]:
            op = self.next().t
            e = ('bin', op, e, self.binary(lvl + 1))
        return e

    def cast_expr(self):
        if self.at('(') and self.starts_type(self.peek(1)):
            self.next()
            ti = self.type_name('cast')
            self.expect(')')
            if self.at('{'):
                t = self.peek()
                self.init_list('compound-literal')
                return self.postfix_rest(('compound', ti))
            return ('cast', ti, self.cast_expr())
        return self.unary()

    def unary(self):
        t = self.peek()
        if t.k == 'punct':
            if t.t in ('++', '--'):
                self.next()
                return ('preinc', t.t, self.unary())
            if t.t in ('&', '*', '+', '-', '~', '!'):
                self.next()
                return ('un', t.t, self.cast_expr())
            if t.t == '&&':
                self.next()
                n = self.next()
                return ('labeladdr', n.t)
        elif t.k == 'id':
            if t.t == 'sizeof' or t.t in ALIGNOFKW:
                self.next()
                kind = 'sizeof' if t.t == 'sizeof' else 'alignof'
                if t.t != 'sizeof':
                    self.S.rec('kw:' + t.t, t)
                if self.at('(') and self.starts_type(self.peek(1)):
                    self.next()
                    ti = self.type_name(kind)
                    self.expect(')')
                    if self.at('{'):
                        self.init_list('compound-literal')
                        return (kind + '-expr', self.postfix_rest(('compound', ti)))
                    return (kind + '-type', ti)
                return (kind + '-expr', self.unary())
            if t.t == EXTKW:
                self.next()
                self.S.rec('ext|expr', t)
                return ('ext', self.cast_expr())
            if t.t in ('__real__', '__imag__', '__real', '__imag'):
                self.next()
                return ('realimag', self.cast_expr())
        return self.postfix()

    def postfix(self):
        t = self.next()
        if t.k == 'num':
            e = ('float', t.t) if is_float(t.t) else ('int', t.t)
        elif t.k == 'chr':
            e = ('char', t.t)
        elif t.k == 'str':
            while self.peek().k == 'str':
                self.next()
            e = ('str',)
        elif t.t == '(':
            if self.at('{'):
                # statement expression
                depth = 0
                while True:
                    x = self.next()
                    if x.k == 'eof':
                        raise ParseError('eof in stmt expr')
                    if x.t == '{':
                        depth += 1
                    elif x.t == '}':
                        depth -= 1
                        if depth == 0:
                            break
                self.expect(')')
                e = ('stmtexpr',)
            else:
                e = ('paren', self.expr())
                self.expect(')')
        elif t.k == 'id':
            w = t.t
            if w == '__builtin_offsetof':
                self.expect('(')
                self.type_name('offsetof')
                self.expect(',')
                self.next()
                while self.at('.') or self.at('['):
                    if self.accept('.'):
                        self.next()
                    else:
                        self.next()
                        self.expr()
                        self.expect(']')
                self.expect(')')
                e = ('offsetof',)
            elif w == '__builtin_va_arg':
                self.expect('(')
                self.assign_expr()
                self.expect(',')
                self.type_name('va_arg')
                self.expect(')')
                e = ('builtin', w)
            elif w == '__builtin_types_compatible_p':
                self.expect('(')
                self.type_name('x')
                self.expect(',')
                self.type_name('x')
                self.expect(')')
                e = ('builtin', w)
            elif w == '_Generic':
                self.expect('(')
                self.assign_expr()
                while self.accept(','):
                    if not self.accept('default'):
                        self.type_name('generic')
                    self.expect(':')
                    self.assign_expr()
                self.expect(')')
                e = ('generic',)
            elif w in KEYWORDS and w not in ('_Float32', '_Float64', '_Float128', '_Float32x',
                                             '_Float64x', '__func__', '__FUNCTION__',
                                             '__PRETTY_FUNCTION__', 'bool', 'noreturn', 'alignas',
                                             'thread_local', 'static_assert'):
                raise ParseError(f'keyword {w} in expression at {short(t.f)}:{t.l}')
            elif w in self.enumerators:
                e = ('enumconst', w)
            elif w.startswith('__builtin_'):
                e = ('builtinid', w)
            else:
                e = ('id', w)
        else:
            raise ParseError(f'unexpected {t.t!r} in expression at {short(t.f)}:{t.l}')
        return self.postfix_rest(e)

    def postfix_rest(self, e):
        while True:
            t = self.peek()
            if t.t == '[':
                self.next()
                i = self.expr()
                self.expect(']')
                e = ('index', e, i)
            elif t.t == '(' and t.k == 'punct':
                self.next()
                args = []
                while not self.at(')'):
                    args.append(self.assign_expr())
                    if not self.accept(','):
                        break
                self.expect(')')
                if e[0] == 'builtinid':
                    e = ('builtincall', e[1], args)
                else:
                    e = ('call', e, args)
            elif t.t in ('.', '->'):
                self.next()
                self.next()
                e = ('member', t.t, e)
            elif t.t in ('++', '--'):
                self.next()
                e = ('postinc', e)
            else:
                return e

    # ---------------------------------------------------------------------- expression analysis
    def record_expr(self, e, ctx, tok):
        forms = set()
        names_param = False
        params = set()
        for sc in self.param_scopes:
            params.update(sc)

        def walk(e):
            """Return (type category, in_subset)."""
            nonlocal names_param
            k = e[0]
            if k == 'int':
                forms.add('int-literal')
                return 'int', True
            if k == 'char':
                forms.add('char-literal')
                return 'int', True
            if k == 'float':
                forms.add('float-literal')
                return 'float', True
            if k == 'str':
                forms.add('string-literal')
                return 'ptr', False
            if k == 'enumconst':
                forms.add('enumerator')
                return 'int', True
            if k == 'id':
                if e[1] in params:
                    names_param = True
                    forms.add('identifier:parameter')
                else:
                    forms.add('identifier:object/function')
                return 'unknown', False
            if k == 'paren':
                return walk(e[1])
            if k == 'un':
                c, ok = walk(e[2])
                if e[1] in ('&', '*'):
                    forms.add('address-of' if e[1] == '&' else 'dereference')
                    return 'unknown', False
                forms.add('unary ' + e[1])
                return c, ok and c == 'int'
            if k == 'bin':
                ca, oka = walk(e[2])
                cb, okb = walk(e[3])
                forms.add('binary')
                cat = 'int' if (ca == 'int' and cb == 'int') else (
                    'float' if 'float' in (ca, cb) and 'unknown' not in (ca, cb) and 'ptr' not in (ca, cb) else 'unknown')
                if e[1] in ('<', '>', '<=', '>=', '==', '!=', '&&', '||'):
                    rc = 'int'
                else:
                    rc = cat
                ok = oka and okb and ca == 'int' and cb == 'int'
                if oka and okb and not ok and cat == 'float':
                    forms.add('floating-arithmetic')
                return rc, ok
            if k == 'cond':
                c0, o0 = walk(e[1])
                c1, o1 = walk(e[2])
                c2, o2 = walk(e[3])
                forms.add('conditional')
                return (c1 if c1 == c2 else 'unknown'), o0 and o1 and o2 and c0 == 'int' and c1 == c2 == 'int'
            if k == 'elvis':
                forms.add('elvis ?:')
                walk(e[1]); walk(e[2])
                return 'unknown', False
            if k == 'cast':
                c, ok = walk(e[2])
                tc = e[1]['cat']
                if tc == 'int':
                    forms.add('cast-to-integer')
                    if c == 'float':
                        forms.add('cast-float-to-int')
                    return 'int', ok and c in ('int', 'float')
                forms.add(f'cast-to-{tc}')
                return tc, False
            if k in ('sizeof-type', 'alignof-type'):
                forms.add(k)
                return 'int', True
            if k in ('sizeof-expr', 'alignof-expr'):
                forms.add(k)
                c, ok = walk(e[1])
                return 'int', ok
            if k == 'comma':
                forms.add('comma')
                walk(e[1]); walk(e[2])
                return 'unknown', False
            if k == 'assign':
                forms.add('assignment')
                walk(e[2]); walk(e[3])
                return 'unknown', False
            if k == 'compound':
                forms.add('compound-literal')
                return 'unknown', False
            if k == 'stmtexpr':
                forms.add('statement-expression')
                return 'unknown', False
            if k == 'offsetof':
                forms.add('__builtin_offsetof')
                return 'int', False
            if k == 'builtin':
                forms.add('builtin:' + e[1])
                return 'unknown', False
            if k == 'builtincall':
                forms.add('builtin-call:' + e[1])
                for a in e[2]:
                    walk(a)
                return 'unknown', False
            if k == 'builtinid':
                forms.add('builtin-id:' + e[1])
                return 'unknown', False
            if k == 'call':
                forms.add('call')
                walk(e[1])
                for a in e[2]:
                    walk(a)
                return 'unknown', False
            if k == 'index':
                forms.add('subscript')
                walk(e[1]); walk(e[2])
                return 'unknown', False
            if k == 'member':
                forms.add('member-access ' + e[1])
                walk(e[2])
                return 'unknown', False
            if k in ('preinc', 'postinc'):
                forms.add('increment')
                return 'unknown', False
            if k == 'generic':
                forms.add('_Generic')
                return 'unknown', False
            if k == 'ext':
                forms.add('__extension__-in-expr')
                return walk(e[1])
            if k == 'realimag':
                forms.add('__real__/__imag__')
                return 'unknown', False
            if k == 'labeladdr':
                forms.add('label-address')
                return 'unknown', False
            forms.add('other:' + k)
            return 'unknown', False

        cat, ok = walk(e)
        if ctx.startswith('init:') or ctx == 'typeof':
            ok = False  # part 5: initializers and expression typeof are not yet supported
        shape = 'int' if e[0] == 'int' else (
            'enum' if e[0] == 'enumconst' else ('str' if e[0] == 'str' else 'expr'))
        ex = tokstr(self.toks, idx_of(self, tok), self.i, 100)
        self.S.rec(f'expr|{ctx}|{"ok" if ok else "NOTSUP"}', tok, ex)
        for f in forms:
            self.S.rec(f'exprform|{ctx}|{f}', tok, ex)
            if not ok:
                self.S.rec(f'notsup-form|{f}', tok, f'[{ctx}] {ex}')
        if not ok:
            self.S.rec(f'notsup-ctx|{ctx}', tok, ex)
        return {'shape': shape, 'ok': ok, 'names_param': names_param, 'forms': forms}


def lit_type(text):
    t = text.lower()
    suf = ''
    while t and t[-1] in 'ul':
        suf = t[-1] + suf
        t = t[:-1]
    if t.startswith('0x'):
        v = int(t, 16); dec = False
    elif t.startswith('0b'):
        v = int(t[2:], 2); dec = False
    elif len(t) > 1 and t.startswith('0'):
        v = int(t, 8); dec = False
    else:
        v = int(t); dec = True
    uns = 'u' in suf
    lng = 'l' in suf
    cands = []
    if not lng:
        cands += [(32, False)] if not uns else []
        cands += [(32, True)] if (uns or not dec) else []
    cands += [(64, False)] if not uns else []
    cands += [(64, True)] if (uns or not dec) else []
    cands += [(64, True)]
    for b, u in cands:
        if (u and v <= 2**b - 1) or (not u and v <= 2**(b - 1) - 1):
            return (v, b, u)
    return (v, 128, True)


def wrap(v, b, u):
    m = (1 << b) - 1
    v &= m
    if not u and v >> (b - 1):
        v -= 1 << b
    return (v, b, u)


def promote(x):
    v, b, u = x
    if b < 32:
        return (v, 32, False)
    return x


def arith(a, b):
    a, b = promote(a), promote(b)
    if a[1] == b[1]:
        return a[1], a[2] or b[2]
    hi, lo = (a, b) if a[1] > b[1] else (b, a)
    return hi[1], hi[2]


def ev_int(e, p):
    k = e[0]
    if k == 'int':
        return lit_type(e[1])
    if k == 'char':
        body = e[1][1:-1]
        if body.startswith('\\'):
            esc = {'n': 10, 't': 9, '0': 0, '\\': 92, "'": 39, 'r': 13}
            c = esc.get(body[1:], None)
            if c is None:
                c = int(body[1:], 8) if body[1:].isdigit() else ord(body[1])
        else:
            c = ord(body)
        return (c, 32, False)
    if k == 'enumconst':
        return p.enum_vals[e[1]]
    if k == 'paren' or k == 'ext':
        return ev_int(e[1], p)
    if k in ('sizeof-type', 'sizeof-expr', 'alignof-type', 'alignof-expr'):
        return (8, 64, True)   # placeholder: layout not computed here
    if k == 'cast':
        x = ev_int(e[2], p)
        ti = e[1].get('int')
        if ti is None:
            raise ValueError
        return promote(wrap(x[0], ti[0], ti[1])) if ti[0] < 32 else wrap(x[0], ti[0], ti[1])
    if k == 'un':
        x = promote(ev_int(e[2], p))
        if e[1] == '-':
            return wrap(-x[0], x[1], x[2])
        if e[1] == '+':
            return x
        if e[1] == '~':
            return wrap(~x[0], x[1], x[2])
        if e[1] == '!':
            return (int(x[0] == 0), 32, False)
        raise ValueError
    if k == 'cond':
        c = ev_int(e[1], p)
        a = ev_int(e[2], p)
        b = ev_int(e[3], p)
        bits, u = arith(a, b)
        return wrap((a if c[0] else b)[0], bits, u)
    if k == 'bin':
        op = e[1]
        a = ev_int(e[2], p)
        if op == '&&':
            return (int(bool(a[0]) and bool(ev_int(e[3], p)[0])), 32, False)
        if op == '||':
            return (int(bool(a[0]) or bool(ev_int(e[3], p)[0])), 32, False)
        b = ev_int(e[3], p)
        if op in ('<<', '>>'):
            pa = promote(a)
            if op == '<<':
                return wrap(pa[0] << b[0], pa[1], pa[2])
            return wrap(pa[0] >> b[0], pa[1], pa[2])
        bits, u = arith(a, b)
        x = wrap(a[0], bits, u)[0]
        y = wrap(b[0], bits, u)[0]
        if op in ('<', '>', '<=', '>=', '==', '!='):
            r = {'<': x < y, '>': x > y, '<=': x <= y, '>=': x >= y, '==': x == y, '!=': x != y}[op]
            return (int(r), 32, False)
        if op == '+': r = x + y
        elif op == '-': r = x - y
        elif op == '*': r = x * y
        elif op == '/':
            q = abs(x) // abs(y); r = q if (x < 0) == (y < 0) else -q
        elif op == '%':
            q = abs(x) // abs(y); q = q if (x < 0) == (y < 0) else -q; r = x - q * y
        elif op == '&': r = x & y
        elif op == '|': r = x | y
        elif op == '^': r = x ^ y
        else:
            raise ValueError
        return wrap(r, bits, u)
    raise ValueError(k)


def is_float(s):
    sl = s.lower()
    if sl.startswith('0x'):
        return 'p' in sl or '.' in sl
    return '.' in sl or 'e' in sl or sl.endswith('f') and not sl.startswith('0x')


def idx_of(p, tok):
    # find index of tok scanning backwards from p.i
    j = p.i - 1
    while j >= 0 and p.toks[j] is not tok:
        j -= 1
        if p.i - j > 400:
            return p.i
    return max(j, 0)


def lb_idx(p, tok):
    return idx_of(p, tok)


# ------------------------------------------------------------------------------- body scan
def scan_body(toks, a, b, S):
    prev = None
    for j in range(a, b):
        t = toks[j]
        w = t.t
        if t.k == 'id':
            if w in ('__label__', '__auto_type'):
                S.rec('body:' + w, t)
            elif w in ASMKW:
                S.rec('body:asm-statement', t)
            elif w.startswith('__builtin_'):
                S.rec('body:builtin|' + w, t)
            elif w == 'case':
                k = j + 1
                while k < b and toks[k].t != ':':
                    if toks[k].t == '...':
                        S.rec('body:case-range', t)
                    k += 1
            elif w == 'goto' and j + 1 < b and toks[j + 1].t == '*':
                S.rec('body:computed-goto', t)
        elif w == '(' and j + 1 < b and toks[j + 1].t == '{':
            S.rec('body:statement-expression', t)
        elif w == '&&' and prev is not None and prev.t in ('(', '=', ',', 'return', '{', '?', ':') \
                and j + 1 < b and toks[j + 1].k == 'id':
            S.rec('body:label-address', t)
        prev = t


def analyze_file(arg):
    path, header = arg
    text = open(path).read()
    toks, pragmas = tokenize(text)
    S = Stats()
    p = Parser(toks, S)
    errors = []
    p.translation_unit(errors)
    # token-level counts
    in_body = bytearray(len(toks))
    for a, b in p.body_ranges:
        for j in range(a, b):
            in_body[j] = 1
        scan_body(toks, a, b, S)
    in_struct = bytearray(len(toks) + 1)
    for a, b in p.struct_ranges:
        for j in range(a, b):
            in_struct[j] = 1
    for j, t in enumerate(toks):
        if t.k == 'id' and (t.t in KEYWORDS or t.t.startswith('__builtin')):
            S.rec(('kwtok-body|' if in_body[j] else 'kwtok|') + t.t, t)
        if t.k == 'str' and t.t[0] != '"':
            S.rec('prefixed-string|' + t.t.split('"')[0], t)
        if t.k == 'chr' and t.t[0] != "'":
            S.rec('prefixed-char|' + t.t.split("'")[0], t)
        if t.k == 'num' and t.t.lower().startswith('0b'):
            S.rec('binary-literal', t, t.t)
        if t.k == 'other':
            S.rec('odd-char|' + t.t, t)
        if t.k == 'id' and '$' in t.t:
            S.rec('dollar-ident', t, t.t)
    for (ix, s, f, ln) in pragmas:
        where = 'in-record' if ix < len(toks) and in_struct[ix] else 'between-decls'
        S.rec(f'pragma|{s}|{where}', Tok('p', s, f, ln, 1))
    ntok = len(toks)
    nbody = sum(in_body)
    fdefs = [(t.f, t.l, name, kind, size, attrs) for (t, name, kind, size, attrs) in S.misc.get('fdefs', [])]
    mp = p.max_paren_nest
    md = p.max_decl_nest
    bb = max(S.misc.get('brace', [(0, None)]), key=lambda x: x[0])
    S.misc = {}
    return dict(header=header, ntok=ntok, nbody=nbody, errors=errors[:5], nerr=len(errors),
                ev={k: v for k, v in S.ev.items()}, fdefs=fdefs,
                maxparen=(mp[0], (mp[1].f, mp[1].l) if mp[1] else None),
                maxnest=(md[0], (md[1].f, md[1].l) if md[1] else None),
                maxbrace=(bb[0], (bb[1].f, bb[1].l) if bb[1] else None))


def main():
    R = '/tmp/p5research'
    for t in sys.argv[1:]:
        res = json.load(open(f'{R}/pp/{t}.json'))
        corpus = [(f'{R}/pp/{t}/{r["i"]}.i', r['name']) for r in res if r['subc'] == 0 and r['clang'] == 0]
        with Pool(16) as pool:
            out = pool.map(analyze_file, corpus, chunksize=4)
        pickle.dump(out, open(f'{R}/{t}.pkl', 'wb'))
        nerr = [o for o in out if o['nerr']]
        print(t, len(out), 'headers; parse errors in', len(nerr))
        for o in nerr[:30]:
            print('  ', o['header'], o['nerr'], o['errors'][:2])


if __name__ == '__main__':
    main()
