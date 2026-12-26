#!/usr/bin/env python3
"""Measure the record layouts described by layout fixtures with real compilers.

Usage: measure-layout.py FIXTURES [--expect OUT] [--json OUT] [--md OUT] [--only NAME...]
                         [--c NAME] [--keep DIR]

  --expect OUT  write the fixtures with their measured expectations (tests/layout/expected.txt);
                not with --only, as the file holds every fixture
  --json OUT    write the raw results, one object per fixture, target and compiler
  --md OUT      write the report (without it, the report goes to the standard output)
  --only NAME   measure only these fixtures
  --c NAME      print the C generated for one fixture and exit
  --keep DIR    keep the generated files in DIR (otherwise a temporary directory is removed)

For every fixture, it generates C and compiles it with -S for each target: Clang (`clang
--target=TARGET`) for all four, GCC (`gcc`, `aarch64-linux-gnu-gcc`) for the two Linux ones. It
needs those compilers, so it runs on an x86-64 Linux machine. From the assembler output it reads:
- sizeof and _Alignof of every record, typedef and enumeration, sizeof and __alignof__ of every
  object, offsetof of every named member that is not a bit-field (an array of unsigned long long
  emitted as data);
- the bits of every named bit-field: one object with the field set to -1 (1 for _Bool), all
  others zero, gives the bits it occupies; one with the field set to 1 gives its lowest value
  bit (the LSB-first check);
- the signedness of every bit-field (Clang only: it folds ((struct S){.f = -1}).f < 0).
For Clang, the bit positions are also checked against -fdump-record-layouts-complete, in a
separate run, by the path of each bit-field: the option perturbs layout (see measure()). It does
so wrongly for a record with a nested record that has attributes after its closing brace, and
for every record that uses it (by tag, typedef or array), so no bit-field of a fixture that has
such a nested record is checked against it.

A fixture is rejected, and expected to be an error on every target, only if every compiler that
ran returned non-zero after printing an error located in the fixture's declarations (errors in
the lines the script adds to measure them may follow). Anything else ends the run with status 1
and writes no output file: a compiler that is missing, is not for its target, crashes, fails
without an error for the source, prints a fatal error (`fatal error: error closing x.s: File too
large` is not a rejection, even with the source's location), an error located outside the source
or errors only in the measurements, or writes no assembler output; missing or
malformed data in that output; a bit-field whose bits are not contiguous or whose value 1 is not
at its lowest bit; a Clang bit-field that its layout dump does not show at the measured place;
a fixture that some compilers accept and others reject; a fixture with an `arrays clang` line that
GCC and Clang agree on. A malformed fixture file ends it with status 2.

The expectation file holds the fixtures with `expect` lines: on a Linux target GCC's result
where GCC and Clang disagree, with Clang's as a comment, but for a fixture with an `arrays clang`
line Clang's, with GCC's as a comment; on a macOS target Clang's. The script reads its own
expectation file back as a fixture file, with the same results.

Fixture format (one item per line, '#' starts a comment, tokens separated by blanks):

  fixture NAME                 start a fixture (a separate translation unit)
  arrays clang                 on Linux too, the fixture is laid out as Clang does: it has an
                               array of atomic elements, which GCC aligns as if they were not
                               atomic, too little for its own atomic accesses. An error where
                               GCC and Clang agree. No C
  pack N | pack push [N] | pack pop | pack reset | pack
                               #pragma pack(N) / (push[, N]) / (pop) / () / (); at file scope
                               or between the members of a record, where it is written
  enum TAG [packed] [aligned(N)] V...
                               enum __attribute__((packed)) TAG { TAG_0 = V0, ... }
                               __attribute__((aligned(N)))
  typedef NAME[DIM]... TYPE [ATTR...]
                               typedef TYPE NAME[DIM]... ATTRS; DIM is a number
  object NAME[DIM]... TYPE [ATTR...]
                               an object at file scope (measured: sizeof, __alignof__); DIM is a
                               number
  struct TAG [ATTR...]         open a record definition (attributes on the definition: C puts
  union TAG [ATTR...]          them after `struct`); members follow, one per line, closed by
  end                          'end'

  members:
  TYPE NAME[DIM]... [:W] [ATTR...]   a member; DIM is a number, 0, or empty (flexible)
  TYPE :W [ATTR...]                  an unnamed bit-field
  pack ...                           #pragma pack between two members
  struct [ATTR...]                   a nested record of unnamed type (the attributes after
  union [ATTR...]                    `struct`), its members, closed by
  end [TYPEATTR...] [NAME[DIM]... [MEMBERATTR...]]
                                     'end' with the member's name (none: an anonymous member).
                                     packed and aligned before the name attach to the record
                                     type (C: after its closing brace), the attributes after
                                     the name to the member; alignas attaches to the member
                                     wherever it is written (C: before `struct`).

  TYPE: bool char schar uchar short ushort int sint uint long ulong llong ullong int128
        uint128 float double ldouble cfloat cdouble cldouble ptr, struct:TAG, union:TAG,
        enum:TAG, or a typedef NAME of the fixture defined before; atomic:TYPE
        (`_Atomic(TYPE)`, TYPE not itself of this form nor qualified); const:TYPE and
        volatile:TYPE (`TYPE const`, `TYPE volatile`: the qualifiers of the declaration, after
        those a typedef has; each at most once)
  ATTR: packed | aligned | aligned(N) | alignas(N)   (alignas: _Alignas, members and objects)
        The attributes of a line are written in their order, so several `aligned` on one
        record definition or typedef reach the compiler in that order.

  No member may be named `size` or `align`, at any depth: those are the keys of a record's own
  size and alignment in the expectations.

  expect TARGET[,TARGET...] KIND:NAME size=N align=N MEMBER=OFFSET BITFIELD=bBIT:WIDTH
  expect TARGET[,TARGET...] error
                               the expectations, written by --expect, ignored when read

Every record with a tag, every typedef, every enumeration and every object is measured;
members inside array members are not.
"""

import argparse
import concurrent.futures
import json
import os
import re
import subprocess
import sys
import tempfile

TARGETS = ["x86_64-linux-gnu", "aarch64-linux-gnu", "arm64-apple-macos", "x86_64-apple-macos"]
GCC = {"x86_64-linux-gnu": ["gcc"], "aarch64-linux-gnu": ["aarch64-linux-gnu-gcc"]}
# The first component of what `-dumpmachine` prints, for each architecture.
MACHINE_ARCH = {"x86_64": ("x86_64",), "aarch64": ("aarch64", "arm64")}
COMPILE_FLAGS = ["-std=gnu11", "-O0", "-w", "-fno-common", "-S"]
# How many failures are printed before the rest are counted.
MAX_FAILURES_SHOWN = 20

BASE_TYPES = {
    "bool": "_Bool", "char": "char", "schar": "signed char", "uchar": "unsigned char",
    "short": "short", "ushort": "unsigned short", "int": "int", "sint": "signed int",
    "uint": "unsigned int", "long": "long", "ulong": "unsigned long", "llong": "long long",
    "ullong": "unsigned long long", "int128": "__int128", "uint128": "unsigned __int128",
    "float": "float", "double": "double", "ldouble": "long double",
    "cfloat": "float _Complex", "cdouble": "double _Complex",
    "cldouble": "long double _Complex", "ptr": "void *",
}


class FixtureError(Exception):
    """A malformed fixture file."""


class MeasureError(Exception):
    """A failure that ends the run: of a compiler, of its output or of a cross-check."""


# ---------------------------------------------------------------------------------------------
# Parsing fixtures


class Member:
    def __init__(self):
        self.type = None  # type token, or None for a nested record
        self.record = None  # nested Record
        self.name = None
        self.dims = []  # list of strings ("" for flexible)
        self.width = None
        self.attrs = []  # the member's attributes


class Pack:
    """A #pragma pack between the members of a record."""

    def __init__(self, args):
        self.args = args


class Record:
    def __init__(self, kind, tag, attrs):
        self.kind = kind
        self.tag = tag
        self.attrs = attrs  # after `struct`
        self.trailing_attrs = []  # after the closing brace (a nested record only)
        self.members = []  # Member and Pack


class Fixture:
    def __init__(self, name):
        self.name = name
        self.items = []  # ("pack", args) | ("enum", ...) | ("typedef", ...) | ("record", R)
        self.lines = []
        self.typedefs = set()
        self.arrays_clang = False  # laid out as Clang does on Linux too


ATTR_RE = re.compile(r"^(packed|aligned(\(\d+\))?|alignas\(\d+\))$")
NAME_RE = re.compile(r"^([A-Za-z_]\w*)((\[\d*\])*)$")
ENUM_ALIGNED_RE = re.compile(r"^aligned\(\d+\)$")
INT_RE = re.compile(r"^-?(0[xX][0-9a-fA-F]+|\d+)$")


def split_attrs(tokens, where):
    for t in tokens:
        if not ATTR_RE.match(t):
            raise FixtureError(f"{where}: bad attribute {t!r}")
    return list(tokens)


def check_pack(args, where):
    ok = (not args or args in (["pop"], ["reset"], ["push"])
          or (len(args) == 1 and args[0].isdigit())
          or (len(args) == 2 and args[0] == "push" and args[1].isdigit()))
    if not ok:
        raise FixtureError(f"{where}: bad pack {' '.join(args)!r}")
    return args


# What starts the TYPE of an atomic type.
ATOMIC = "atomic:"
# What starts a qualified TYPE, with the qualifier.
QUALIFIERS = {"const:": "const", "volatile:": "volatile"}


def split_qualifiers(tok):
    """(the prefixes of QUALIFIERS that start tok, in their order; the rest of tok)."""
    prefixes = []
    while True:
        prefix = next((q for q in QUALIFIERS if tok.startswith(q)), None)
        if prefix is None:
            return prefixes, tok
        prefixes.append(prefix)
        tok = tok[len(prefix):]


def check_type(tok, fx, where):
    prefixes, rest = split_qualifiers(tok)
    if prefixes and len(set(prefixes)) == len(prefixes):
        check_type(rest, fx, where)
        return tok
    if tok.startswith(ATOMIC) and not tok[len(ATOMIC):].startswith((ATOMIC, *QUALIFIERS)):
        check_type(tok[len(ATOMIC):], fx, where)
        return tok
    if tok in BASE_TYPES or tok in fx.typedefs:
        return tok
    for k in ("struct", "union", "enum"):
        if tok.startswith(k + ":") and re.match(r"^[A-Za-z_]\w*$", tok[len(k) + 1:]):
            return tok
    raise FixtureError(f"{where}: unknown type {tok!r}")


# The keys of a record's own size and alignment in the expectations.
RESERVED_MEMBER_NAMES = ("size", "align")


def parse_name(tok, where):
    nm = NAME_RE.match(tok)
    if not nm:
        raise FixtureError(f"{where}: bad member name {tok!r}")
    if nm.group(1) in RESERVED_MEMBER_NAMES:
        raise FixtureError(f"{where}: a member may not be named {nm.group(1)!r}, a key of the "
                           f"record's own size and alignment")
    return nm.group(1), re.findall(r"\[(\d*)\]", nm.group(2))


def parse_member_decl(tokens, fx, where):
    """TYPE NAME[DIM] [:W] [ATTR...] or TYPE :W [ATTR...]"""
    m = Member()
    m.type = check_type(tokens[0], fx, where)
    rest = tokens[1:]
    if rest and not rest[0].startswith(":") and not ATTR_RE.match(rest[0]):
        m.name, m.dims = parse_name(rest[0], where)
        rest = rest[1:]
    if rest and rest[0].startswith(":"):
        w = rest[0][1:] or (rest[1] if len(rest) > 1 else "")
        if not w.isdigit():
            raise FixtureError(f"{where}: bad width")
        m.width = int(w)
        rest = rest[1:] if rest[0] != ":" else rest[2:]
    m.attrs = split_attrs(rest, where)
    return m


def parse_nested_end(toks, closed, where):
    """end [TYPEATTR...] [NAME[DIM]... [MEMBERATTR...]]: the member of a nested record."""
    mem = Member()
    mem.record = closed
    rest = toks[1:]
    i = 0
    while i < len(rest) and ATTR_RE.match(rest[i]):
        (mem.attrs if rest[i].startswith("alignas") else closed.trailing_attrs).append(rest[i])
        i += 1
    if i < len(rest):
        mem.name, mem.dims = parse_name(rest[i], where)
        mem.attrs += split_attrs(rest[i + 1:], where)
    return mem


def parse_enum(toks, where):
    """enum TAG [packed] [aligned(N)] V..."""
    if len(toks) < 2 or not re.match(r"^[A-Za-z_]\w*$", toks[1]):
        raise FixtureError(f"{where}: an enumeration needs a tag")
    rest = toks[2:]
    packed = rest[:1] == ["packed"]
    if packed:
        rest = rest[1:]
    aligned = None
    if rest and ENUM_ALIGNED_RE.match(rest[0]):
        aligned = rest[0]
        rest = rest[1:]
    if not rest or not all(INT_RE.match(v) for v in rest):
        raise FixtureError(f"{where}: an enumeration needs values, decimal or hexadecimal integers")
    return ("enum", toks[1], packed, aligned, rest)


def parse_fixtures(text):
    fixtures = []
    names = set()
    fx = None
    stack = []  # open records
    for lineno, raw in enumerate(text.splitlines(), 1):
        line = raw.split("#", 1)[0].strip()
        if not line:
            continue
        where = f"line {lineno}"
        toks = line.split()
        kw = toks[0]
        if kw == "expect":  # expectations written by --expect; not part of the definition
            continue
        if kw == "fixture":
            if stack:
                raise FixtureError(f"{where}: unclosed record")
            if len(toks) != 2 or toks[1] in names:
                raise FixtureError(f"{where}: a fixture needs a name of its own")
            fx = Fixture(toks[1])
            names.add(fx.name)
            fixtures.append(fx)
            continue
        if fx is None:
            raise FixtureError(f"{where}: no fixture")
        fx.lines.append(line)
        if stack:
            rec = stack[-1]
            if kw == "end":
                closed = stack.pop()
                if stack:
                    stack[-1].members.append(parse_nested_end(toks, closed, where))
                else:
                    if len(toks) > 1:
                        raise FixtureError(f"{where}: 'end' of a top-level record takes nothing")
                    fx.items.append(("record", closed))
                continue
            if kw in ("struct", "union"):
                if any(a.startswith("alignas") for a in toks[1:]):
                    raise FixtureError(f"{where}: alignas applies to a member, not to a type")
                stack.append(Record(kw, None, split_attrs(toks[1:], where)))
                continue
            if kw == "pack":
                rec.members.append(Pack(check_pack(toks[1:], where)))
                continue
            rec.members.append(parse_member_decl(toks, fx, where))
            continue
        if kw in ("struct", "union"):
            if len(toks) < 2 or ATTR_RE.match(toks[1]):
                raise FixtureError(f"{where}: a top-level record needs a tag")
            stack.append(Record(kw, toks[1], split_attrs(toks[2:], where)))
        elif kw == "pack":
            fx.items.append(("pack", check_pack(toks[1:], where)))
        elif kw == "enum":
            fx.items.append(parse_enum(toks, where))
        elif kw == "arrays":
            if toks[1:] != ["clang"] or fx.arrays_clang:
                raise FixtureError(f"{where}: `arrays clang`, once in a fixture")
            fx.arrays_clang = True
        elif kw in ("typedef", "object"):
            nm = NAME_RE.match(toks[1]) if len(toks) >= 3 else None
            if not nm or "[]" in toks[1]:
                raise FixtureError(f"{where}: {kw} NAME[DIM]... TYPE [ATTR...]")
            ty = check_type(toks[2], fx, where)
            fx.items.append((kw, toks[1], ty, split_attrs(toks[3:], where)))
            if kw == "typedef":
                fx.typedefs.add(nm.group(1))
        else:
            raise FixtureError(f"{where}: unknown item {kw!r}")
    if stack:
        raise FixtureError("unclosed record at end of file")
    return fixtures


# ---------------------------------------------------------------------------------------------
# Generating C


def c_type(tok):
    prefixes, rest = split_qualifiers(tok)
    if prefixes:
        return " ".join([c_type(rest)] + [QUALIFIERS[q] for q in prefixes])
    if tok.startswith(ATOMIC):
        return f"_Atomic({c_type(tok[len(ATOMIC):])})"
    if tok in BASE_TYPES:
        return BASE_TYPES[tok]
    for k in ("struct", "union", "enum"):
        if tok.startswith(k + ":"):
            return k + " " + tok[len(k) + 1:]
    return tok  # a typedef name


def c_attrs(attrs):
    gnu = [a for a in attrs if not a.startswith("alignas")]
    return f" __attribute__(({', '.join(gnu)}))" if gnu else ""


def c_alignas(attrs):
    return "".join(f"_Alignas{a[len('alignas'):]} " for a in attrs if a.startswith("alignas"))


def c_dims(dims):
    return "".join(f"[{d}]" for d in dims)


def c_pragma_pack(args):
    if not args or args == ["reset"]:
        return "#pragma pack()"
    if args[0] == "push":
        return "#pragma pack(push%s)" % ("".join(", " + a for a in args[1:]))
    if args[0] == "pop":
        return "#pragma pack(pop)"
    return "#pragma pack(%s)" % args[0]


def gen_record(rec, indent):
    pad = "  " * indent
    out = [f"{rec.kind}{c_attrs(rec.attrs)}{' ' + rec.tag if rec.tag else ''} {{"]
    for m in rec.members:
        if isinstance(m, Pack):
            out.append(f"{pad}  {c_pragma_pack(m.args)}")
            continue
        name = (" " + m.name + c_dims(m.dims)) if m.name else ""
        if m.record:
            body = gen_record(m.record, indent + 1)
            out.append(f"{pad}  {c_alignas(m.attrs)}{body}{c_attrs(m.record.trailing_attrs)}"
                       f"{name}{c_attrs(m.attrs)};")
        else:
            width = f" : {m.width}" if m.width is not None else ""
            out.append(f"{pad}  {c_alignas(m.attrs)}{c_type(m.type)}{name}{width}"
                       f"{c_attrs(m.attrs)};")
    out.append(f"{pad}}}")
    return "\n".join(out)


def has_trailing_attrs(rec):
    """Whether a record nested in rec, at any depth, has attributes after its closing brace."""
    return any(isinstance(m, Member) and m.record
               and (m.record.trailing_attrs or has_trailing_attrs(m.record))
               for m in rec.members)


def walk_members(rec, prefix, in_array=False):
    """Yield (path, member, in_array) for every named member, descending into nested records."""
    for m in rec.members:
        if isinstance(m, Pack):
            continue
        path = prefix
        if m.name:
            path = prefix + [m.name]
            yield path, m, in_array
        if m.record:
            yield from walk_members(m.record, path, in_array or bool(m.dims))


# The line that starts the measurements, after the fixture's declarations.
MEASURE_START = "unsigned long long m__[] = {"


def gen_c(fx):
    """Return (C source, [(key, expression)] measured in m__, [(key, record type, designator,
    is_bool, width, checked against Clang's layout dump)] of the bit-fields)."""
    lines = ["/* fixture %s */" % fx.name]
    meas = []
    bitfields = []
    # Clang's dump is wrong from such a nested record on, wherever its record is used.
    dump_checked = not any(item[0] == "record" and has_trailing_attrs(item[1])
                           for item in fx.items)
    for item in fx.items:
        kind = item[0]
        if kind == "pack":
            lines.append(c_pragma_pack(item[1]))
        elif kind == "enum":
            _, tag, packed, aligned, vals = item
            attrs = " __attribute__((packed))" if packed else ""
            trailing = f" __attribute__(({aligned}))" if aligned else ""
            body = ", ".join(f"{tag}_{i} = {v}" for i, v in enumerate(vals))
            lines.append(f"enum{attrs} {tag} {{ {body} }}{trailing};")
            meas.append((f"enum {tag}.size", f"sizeof(enum {tag})"))
            meas.append((f"enum {tag}.align", f"_Alignof(enum {tag})"))
        elif kind == "typedef":
            _, declarator, ty, attrs = item
            name = declarator.split("[", 1)[0]
            lines.append(f"typedef {c_type(ty)} {declarator}{c_attrs(attrs)};")
            meas.append((f"typedef {name}.size", f"sizeof({name})"))
            meas.append((f"typedef {name}.align", f"_Alignof({name})"))
        elif kind == "object":
            _, declarator, ty, attrs = item
            name = declarator.split("[", 1)[0]
            lines.append(f"{c_alignas(attrs)}{c_type(ty)} {declarator}{c_attrs(attrs)};")
            meas.append((f"object {name}.size", f"sizeof({name})"))
            meas.append((f"object {name}.align", f"__alignof__({name})"))
        elif kind == "record":
            rec = item[1]
            lines.append(gen_record(rec, 0) + ";")
            rt = f"{rec.kind} {rec.tag}"
            meas.append((f"{rt}.size", f"sizeof({rt})"))
            meas.append((f"{rt}.align", f"_Alignof({rt})"))
            for path, m, in_array in walk_members(rec, []):
                if in_array:
                    continue
                dotted = ".".join(path)
                if m.width is not None:
                    bitfields.append((f"{rt}.{dotted}", rt, dotted, m.type == "bool", m.width,
                                      dump_checked))
                else:
                    meas.append((f"{rt}.{dotted}", f"__builtin_offsetof({rt}, {dotted})"))
    lines.append(MEASURE_START)
    for key, expr in meas:
        lines.append(f"  {expr}, /* {key} */")
    lines.append("  0 };")
    for i, (key, rt, dotted, is_bool, _, _) in enumerate(bitfields):
        lines.append(f"{rt} bfa{i}__ = {{ .{dotted} = {'1' if is_bool else '-1'} }}; /* {key} */")
        lines.append(f"{rt} bfb{i}__ = {{ .{dotted} = 1 }};")
        lines.append("#ifdef __clang__")
        lines.append(f"int bfs{i}__ = (({rt}){{ .{dotted} = -1 }}).{dotted} < 0;")
        lines.append("#endif")
    return "\n".join(lines) + "\n", meas, bitfields


# ---------------------------------------------------------------------------------------------
# Reading the assembler output

DIRECTIVE_SIZES = {
    ".byte": 1, ".short": 2, ".value": 2, ".hword": 2, ".2byte": 2, ".half": 2,
    ".long": 4, ".int": 4, ".4byte": 4, ".quad": 8, ".xword": 8, ".8byte": 8, ".dword": 8,
}


def parse_c_string(s):
    out = bytearray()
    i = 0
    while i < len(s):
        c = s[i]
        if c == "\\":
            i += 1
            c = s[i]
            if c in "01234567":
                j = i
                while j < len(s) and j < i + 3 and s[j] in "01234567":
                    j += 1
                out.append(int(s[i:j], 8) & 0xFF)
                i = j
                continue
            if c == "x":
                j = i + 1
                while j < len(s) and s[j] in "0123456789abcdefABCDEF":
                    j += 1
                out.append(int(s[i + 1:j], 16) & 0xFF)
                i = j
                continue
            out.append({"n": 10, "t": 9, "r": 13, "b": 8, "f": 12, "v": 11, "a": 7}.get(c, ord(c)))
            i += 1
            continue
        out.append(ord(c))
        i += 1
    return bytes(out)


def read_symbols(asm, arch):
    """Return {symbol: bytes} for every label followed by data directives."""
    syms = {}
    cur = None
    data = None
    word = 4 if arch == "aarch64" else 2
    for raw in asm.splitlines():
        line = raw.strip()
        if not line or line.startswith(("#", "//", ";", "@")):
            continue
        m = re.match(r"^([\w.$]+):(.*)$", line)
        if m:
            if cur is not None:
                syms[cur] = bytes(data)
            cur = m.group(1)
            data = bytearray()
            line = m.group(2).strip()
            if not line:
                continue
        zf = re.match(r"^\.(zerofill|comm|lcomm)\s+(?:[\w.]+,[\w.]+,)?([\w.$]+),(\d+)", line)
        if zf:
            # Mach-O zero-filled data (.zerofill seg,sect,sym,size,align) or a common symbol
            syms[zf.group(2)] = bytes(int(zf.group(3)))
        if cur is None:
            continue
        parts = line.split(None, 1)
        d = parts[0]
        arg = parts[1] if len(parts) > 1 else ""
        arg = re.split(r"\s+(#|//|;)", arg)[0]
        size = DIRECTIVE_SIZES.get(d) or (word if d == ".word" else None)
        if size:
            try:
                vals = [int(v.strip(), 0) & ((1 << (8 * size)) - 1) for v in arg.split(",")]
            except ValueError:  # an expression (labels): not data of ours
                syms[cur] = bytes(data)
                cur = None
                continue
            for v in vals:
                data += v.to_bytes(size, "little")
        elif d in (".zero", ".space", ".skip"):
            a = [x.strip() for x in arg.split(",")]
            data += bytes([int(a[1], 0) & 0xFF if len(a) > 1 else 0]) * int(a[0], 0)
        elif d in (".ascii", ".asciz", ".string"):
            for s in re.findall(r'"((?:[^"\\]|\\.)*)"', arg):
                data += parse_c_string(s)
                if d != ".ascii":
                    data.append(0)
        elif d.startswith(".") and d not in (".p2align", ".align", ".balign", ".globl", ".type",
                                             ".size", ".local", ".weak", ".hidden"):
            # a section change or anything else ends the data of the current symbol
            if d in (".section", ".text", ".data", ".bss", ".ident", ".subsections_via_symbols",
                     ".cfi_startproc", ".zerofill", ".comm", ".lcomm", ".build_version",
                     ".file", ".addrsig", ".const"):
                syms[cur] = bytes(data)
                cur = None
    if cur is not None:
        syms[cur] = bytes(data)
    return syms


def sym(syms, name, macho):
    return syms.get(("_" if macho else "") + name)


# Clang's -fdump-record-layouts-complete: the offset, the bits of a bit-field, and after the
# bar one space, then two for each level of nesting, and the member.
DUMP_LINE = re.compile(r"^\s*(\d+)(?::(\d+)-(\d+))?\s*\| ((?:  )*)(.*?)\s*$")


def dump_member_name(text):
    """The name of the member a dump line shows, or None for an anonymous member (its type
    ends in `)`) or an unnamed bit-field (the last word is part of its type, or its only word,
    a typedef name)."""
    words = text.split()
    if len(words) < 2 or text.endswith(")") or words[-2] in ("struct", "union", "enum"):
        return None
    name = words[-1]
    if not re.match(r"^[A-Za-z_]\w*$", name) or name in BASE_TYPES.values():
        return None
    return name


def read_clang_dump(text):
    """Return {record name: {member path: (bitoffset, width)}} for the bit-fields, the path
    of the named members from the record (`a.x`), anonymous members left out."""
    res = {}
    cur = None
    expect_head = False
    names = []  # the name of the member at each level of nesting below the record
    for line in text.splitlines():
        if line.startswith("*** Dumping AST Record Layout"):
            expect_head = True
            continue
        m = DUMP_LINE.match(line)
        if not m:
            continue
        if expect_head:
            cur = m.group(5)
            res.setdefault(cur, {})
            expect_head = False
            names = []
            continue
        if cur is None:
            continue
        level = len(m.group(4)) // 2
        if level < 1:
            continue
        del names[level - 1:]
        names.extend([None] * (level - 1 - len(names)))
        names.append(dump_member_name(m.group(5)))
        if m.group(2) is None or names[-1] is None:
            continue
        byte, b0, b1 = int(m.group(1)), int(m.group(2)), int(m.group(3))
        path = ".".join(n for n in names if n is not None)
        res[cur][path] = (byte * 8 + b0, b1 - b0 + 1)
    return res


# ---------------------------------------------------------------------------------------------
# Running

# What a compiler prints when it crashes rather than rejects the source.
CRASH_MARKERS = ("internal compiler error", "PLEASE submit a bug report",
                 "frontend command failed", "unable to execute command")


def stderr_tail(text):
    lines = text.strip().splitlines()
    return "\n".join("    " + l for l in lines[-5:]) if lines else "    (nothing on stderr)"


def run_tool(cmd, args, what):
    """Run a compiler; a failure to start it, or its death by a signal, is a MeasureError."""
    try:
        p = subprocess.run(cmd + args, capture_output=True, text=True)
    except OSError as e:
        raise MeasureError(f"{what}: cannot run {cmd[0]!r}: {e.strerror or e}")
    if p.returncode < 0:
        raise MeasureError(f"{what}: {cmd[0]} was killed by signal {-p.returncode}\n" +
                           stderr_tail(p.stderr))
    if any(mark in p.stderr for mark in CRASH_MARKERS):
        raise MeasureError(f"{what}: {cmd[0]} crashed\n" + stderr_tail(p.stderr))
    return p


def source_errors(stderr, cfile, decl_lines, what):
    """The messages of the errors that stderr reports in the first decl_lines lines of the file
    cfile, the fixture's declarations. Errors in the lines after them, where the declarations
    are measured, follow from those and are left out. A fatal error, an error that is not
    located in cfile, or errors only after the declarations are a MeasureError: they say nothing
    about the fixture."""
    pat = re.compile(r"^" + re.escape(cfile) + r":(\d+):(?:\d+:)? error: (.*)$")
    errs = []
    later = []
    for line in stderr.splitlines():
        if not re.search(r"\berror: ", line):
            continue
        m = pat.match(line)
        if not m:
            raise MeasureError(f"{what}: an error that is not the fixture's: {line.strip()}")
        (errs if int(m.group(1)) <= decl_lines else later).append(m.group(2))
    if later and not errs:
        raise MeasureError(f"{what}: an error in the measurements, none in the fixture: "
                           f"{later[0]}")
    return errs


def compile_one(cmd, src, workdir, tag, what):
    """Return (assembler text, None), or (None, the first error) if the compiler rejects the
    fixture's declarations."""
    cfile = os.path.join(workdir, tag + ".c")
    sfile = os.path.join(workdir, tag + ".s")
    with open(cfile, "w") as f:
        f.write(src)
    if os.path.exists(sfile):
        os.remove(sfile)
    p = run_tool(cmd, COMPILE_FLAGS + ["-o", sfile, cfile], what)
    if p.returncode != 0:
        errs = source_errors(p.stderr, cfile, src.splitlines().index(MEASURE_START), what)
        if not errs:
            raise MeasureError(f"{what}: {cmd[0]} returned {p.returncode} without an error for "
                               f"the source\n" + stderr_tail(p.stderr))
        return None, errs[0]
    if not os.path.exists(sfile):
        raise MeasureError(f"{what}: {cmd[0]} wrote no assembler output")
    with open(sfile) as f:
        return f.read(), None


def bits_of(blob):
    return [i for i in range(len(blob) * 8) if blob[i // 8] >> (i % 8) & 1]


def target_command(target, compiler):
    return ["clang", f"--target={target}"] if compiler == "clang" else GCC[target]


def target_arch(target):
    return "aarch64" if target.startswith(("aarch64", "arm64")) else "x86_64"


def check_compiler(target, compiler):
    """Check that the compiler runs and is for the target, from what -dumpmachine prints."""
    cmd = target_command(target, compiler)
    what = f"{compiler} for {target}"
    p = run_tool(cmd, ["-dumpmachine"], what)
    machine = p.stdout.strip()
    if p.returncode != 0 or not machine:
        raise MeasureError(f"{what}: `{' '.join(cmd)} -dumpmachine` failed\n" +
                           stderr_tail(p.stderr))
    if (machine.split("-")[0] not in MACHINE_ARCH[target_arch(target)]
            or ("apple" in machine) != ("apple" in target)):
        raise MeasureError(f"{what}: `{' '.join(cmd)}` is a compiler for {machine}")


def measure(fx, target, compiler, workdir):
    src, meas, bitfields = gen_c(fx)
    macho = "apple" in target
    cmd = target_command(target, compiler)
    tag = f"{fx.name}.{target}.{compiler}"
    what = f"fixture {fx.name}, {compiler} for {target}"
    asm, err = compile_one(cmd, src, workdir, tag, what)
    result = {"fixture": fx.name, "target": target, "compiler": compiler}
    if err:
        result["error"] = err
        return result
    try:
        syms = read_symbols(asm, target_arch(target))
    except (ValueError, IndexError) as e:
        raise MeasureError(f"{what}: malformed assembler output: {e}")
    mblob = sym(syms, "m__", macho)
    if mblob is None:
        raise MeasureError(f"{what}: no data for m__ in the assembler output")
    if len(mblob) != 8 * (len(meas) + 1):
        raise MeasureError(f"{what}: m__ has {len(mblob)} bytes, not {8 * (len(meas) + 1)}")
    out = {}
    for i, (key, _) in enumerate(meas):
        v = int.from_bytes(mblob[8 * i:8 * i + 8], "little")
        obj, field = key.split(".", 1) if not key.startswith(("enum ", "typedef ", "object ")) \
            else key.rsplit(".", 1)
        out.setdefault(obj, {})[field] = v
    dump = {}
    if compiler == "clang" and bitfields:
        # The dump is taken in a separate run: -fdump-record-layouts-complete lays out every
        # record when it is completed, before an attribute after its closing brace applies,
        # and that changes the layout Clang then uses (struct { int b; } __attribute__((packed))
        # as an anonymous member). The dump of a record with such a nested record is wrong
        # (for that record's bit-fields and for those after it: `struct { unsigned x:3; }
        # __attribute__((packed)) n; unsigned y:5;` has y at bit 32 in the dump, 8 in the data),
        # and so is the dump of any record that uses it, which keeps its first layout; so no
        # bit-field of such a fixture is compared with it.
        p = run_tool(cmd, ["-std=gnu11", "-w", "-fsyntax-only", "-Xclang",
                           "-fdump-record-layouts-complete", os.path.join(workdir, tag + ".c")],
                     what + " (layout dump)")
        if p.returncode != 0:
            raise MeasureError(f"{what}: the layout dump failed\n" + stderr_tail(p.stderr))
        dump = read_clang_dump(p.stdout)
    for i, (key, rt, dotted, is_bool, width, dump_checked) in enumerate(bitfields):
        a = sym(syms, f"bfa{i}__", macho)
        b = sym(syms, f"bfb{i}__", macho)
        if a is None or b is None:
            raise MeasureError(f"{what}: {key}: no data for bfa{i}__ or bfb{i}__")
        size = out[rt]["size"]
        if len(a) != size or len(b) != size:
            raise MeasureError(f"{what}: {key}: the objects have {len(a)} and {len(b)} bytes, "
                               f"not the size of {rt}, {size}")
        ba = bits_of(a)
        bb = bits_of(b)
        if not ba or ba != list(range(ba[0], ba[0] + len(ba))):
            raise MeasureError(f"{what}: {key}: the bits of -1 are not contiguous: {ba}")
        if len(ba) != width:
            raise MeasureError(f"{what}: {key}: -1 sets {len(ba)} bits, the width is {width}")
        if bb != [ba[0]]:
            raise MeasureError(f"{what}: {key}: the value 1 sets bits {bb}, not bit {ba[0]}")
        ent = {"bit": ba[0], "width": len(ba)}
        if compiler == "clang":
            s = sym(syms, f"bfs{i}__", macho)
            if s is None or len(s) != 4:
                raise MeasureError(f"{what}: {key}: no data for bfs{i}__")
            ent["signed"] = bool(int.from_bytes(s, "little"))
        if compiler == "clang" and dump_checked:
            d = dump.get(rt, {}).get(dotted)
            if d is None:
                raise MeasureError(f"{what}: {key}: not in Clang's layout dump")
            if d != (ba[0], len(ba)):
                raise MeasureError(f"{what}: {key}: Clang's layout dump says bit {d[0]} width "
                                   f"{d[1]}, the data bit {ba[0]} width {len(ba)}")
            result["dumpChecked"] = result.get("dumpChecked", 0) + 1
        obj, field = key.split(".", 1)
        out.setdefault(obj, {})[field] = ent
    result["layout"] = out
    return result


def check_rejections(fixtures, by):
    """Return a MeasureError for every fixture that some compilers reject and others accept: a
    fixture must be rejected by every compiler or by none."""
    failures = []
    for fx in fixtures:
        runs = [r for (n, _, _), r in by.items() if n == fx.name]
        rejected = [f"{r['compiler']} for {r['target']}" for r in runs if "error" in r]
        if rejected and len(rejected) != len(runs):
            accepted = [f"{r['compiler']} for {r['target']}" for r in runs if "error" not in r]
            failures.append(MeasureError(f"fixture {fx.name}: rejected by {', '.join(rejected)} "
                                         f"but accepted by {', '.join(accepted)}"))
    return failures


def check_array_lines(fixtures, by):
    """Return a MeasureError for every fixture with an `arrays clang` line that GCC and Clang agree
    on for a Linux target: the line says that they do not."""
    return [MeasureError(f"fixture {fx.name}: `arrays clang`, but GCC and Clang agree for {t}")
            for fx in fixtures if fx.arrays_clang for t in GCC
            if expect_tokens(by[(fx.name, t, "gcc")]) == expect_tokens(by[(fx.name, t, "clang")])]


def fmt_layout(r):
    if "error" in r:
        return "ERROR: " + r["error"]
    parts = []
    for obj, fields in r["layout"].items():
        s = f"{obj}: {fields.get('size')}/{fields.get('align')}"
        mem = []
        for k, v in fields.items():
            if k in ("size", "align"):
                continue
            if isinstance(v, dict):
                mem.append(f"{k}@b{v['bit']}:{v['width']}")
            else:
                mem.append(f"{k}@{v}")
        if mem:
            s += " " + " ".join(mem)
        parts.append(s)
    return "; ".join(parts)


def expect_tokens(r):
    """The expectations of one result: [(object, "key=value ...")] or None for an error."""
    if "error" in r:
        return None
    out = []
    for obj, fields in r["layout"].items():
        kv = [f"size={fields.get('size')}", f"align={fields.get('align')}"]
        for k, v in fields.items():
            if k in ("size", "align"):
                continue
            kv.append(f"{k}=b{v['bit']}:{v['width']}" if isinstance(v, dict) else f"{k}={v}")
        out.append((obj.replace(" ", ":"), " ".join(kv)))
    return out


def expect_text(fixtures, by):
    """The fixtures with their expectations. A Linux target expects GCC's result where GCC and
    Clang disagree, with Clang's as a comment, or the reverse for a fixture with an `arrays clang`
    line; macOS expects Clang's."""
    lines = ["# Generated by utils/measure-layout.py --expect from tests/layout/fixtures.txt:",
             "# layout fixtures and their measured layouts. Never edit it by hand.",
             "# expect TARGET[,TARGET...] KIND:NAME size=N align=N member=OFFSET "
             "bitfield=bBIT:WIDTH",
             "# expect TARGET[,TARGET...] error", ""]
    for fx in fixtures:
        lines.append(f"fixture {fx.name}")
        depth = 0
        for l in fx.lines:
            if l == "end" or l.startswith("end "):
                depth -= 1
            lines.append("  " * depth + l)
            if l.split()[0] in ("struct", "union"):
                depth += 1
        per_target = {}
        comments = []
        for t in TARGETS:
            r = by[(fx.name, t, "clang")]
            g = by.get((fx.name, t, "gcc"))
            chosen = r
            if g is not None and expect_tokens(g) != expect_tokens(r):
                chosen, other, name = (r, g, "GCC") if fx.arrays_clang else (g, r, "Clang")
                ot = expect_tokens(other)
                other_text = "an error" if ot is None else "; ".join(f"{o} {kv}" for o, kv in ot)
                comments.append(f"# {t}: GCC and Clang disagree; {name} gives {other_text}")
            per_target[t] = expect_tokens(chosen)
        groups = {}
        for t in TARGETS:
            key = json.dumps(per_target[t])
            groups.setdefault(key, []).append(t)
        for key, ts in groups.items():
            toks = json.loads(key)
            if toks is None:
                lines.append(f"expect {','.join(ts)} error")
            else:
                for obj, kv in toks:
                    lines.append(f"expect {','.join(ts)} {obj} {kv}")
        lines.extend(comments)
        lines.append("")
    return "\n".join(lines)


def md_text(fixtures, by, results):
    md = []
    diffs = []
    for fx in fixtures:
        md.append(f"#### `{fx.name}`\n")
        md.append("```\n" + "\n".join(fx.lines) + "\n```\n")
        groups = {}
        for t in TARGETS:
            groups.setdefault(fmt_layout(by[(fx.name, t, "clang")]), []).append(t)
        for text, ts in groups.items():
            md.append(f"- {', '.join(ts)}: {text}")
        for t in GCC:
            g = by[(fx.name, t, "gcc")]
            c = by[(fx.name, t, "clang")]
            gl = fmt_layout(g)
            if "error" in g and "error" in c:
                md.append(f"- GCC on {t} also rejects it: {g['error']}")
            elif gl != fmt_layout(c):
                md.append(f"- **GCC differs on {t}:** {gl}")
                diffs.append((fx.name, t))
        md.append("")
    nbf = sum(1 for r in results if r["compiler"] == "clang"
              for o in r.get("layout", {}).values() for v in o.values() if isinstance(v, dict))
    nck = sum(r.get("dumpChecked", 0) for r in results)
    md.append(f"Clang bit-fields measured from data: {nbf}; "
              f"also confirmed by Clang's layout dump: {nck}.")
    md.append("GCC/Clang differences on Linux: " +
              (", ".join(f"{n} ({t})" for n, t in diffs) if diffs else "none"))
    return "\n".join(md) + "\n"


def write_file(path, text):
    with open(path, "w") as f:
        f.write(text)


def run_all(fixtures, workdir):
    """Measure every fixture; return the results, or raise SystemExit after printing every
    failure."""
    jobs = []
    for fx in fixtures:
        for t in TARGETS:
            jobs.append((fx, t, "clang"))
            if t in GCC:
                jobs.append((fx, t, "gcc"))

    def guarded(fn, *args):
        try:
            return fn(*args)
        except MeasureError as e:
            return e

    workers = os.cpu_count() or 4
    with concurrent.futures.ThreadPoolExecutor(workers) as ex:
        checks = sorted({(t, c) for _, t, c in jobs})
        failures = [r for r in ex.map(lambda tc: guarded(check_compiler, *tc), checks) if r]
        results = []
        if not failures:
            results = list(ex.map(lambda j: guarded(measure, j[0], j[1], j[2], workdir), jobs))
            failures = [r for r in results if isinstance(r, MeasureError)]
    if not failures:
        by = {(r["fixture"], r["target"], r["compiler"]): r for r in results}
        failures = check_rejections(fixtures, by) + check_array_lines(fixtures, by)
    if failures:
        for e in failures[:MAX_FAILURES_SHOWN]:
            print(f"measure-layout.py: {e}", file=sys.stderr)
        if len(failures) > MAX_FAILURES_SHOWN:
            print(f"measure-layout.py: ... and {len(failures) - MAX_FAILURES_SHOWN} more",
                  file=sys.stderr)
        print("measure-layout.py: no output written", file=sys.stderr)
        raise SystemExit(1)
    return results


def main():
    ap = argparse.ArgumentParser(description="Measure the record layouts of layout fixtures "
                                 "with GCC and Clang.")
    ap.add_argument("fixtures")
    ap.add_argument("--json", help="write the raw results to this file")
    ap.add_argument("--md", help="write the report to this file (default: standard output)")
    ap.add_argument("--only", nargs="*", help="measure only these fixtures")
    ap.add_argument("--expect", help="write the fixtures with their expectations to this file")
    ap.add_argument("--c", help="print the C of one fixture and exit")
    ap.add_argument("--keep", help="directory for the generated files")
    args = ap.parse_args()
    if args.only and args.expect:
        print("measure-layout.py: --expect writes every fixture; it cannot go with --only",
              file=sys.stderr)
        raise SystemExit(2)
    try:
        with open(args.fixtures) as f:
            fixtures = parse_fixtures(f.read())
    except (OSError, FixtureError) as e:
        print(f"measure-layout.py: {args.fixtures}: {e}", file=sys.stderr)
        raise SystemExit(2)
    wanted = [args.c] if args.c else (args.only or [])
    unknown = sorted(set(wanted) - {fx.name for fx in fixtures})
    if unknown:
        print(f"measure-layout.py: no fixture named {', '.join(unknown)}", file=sys.stderr)
        raise SystemExit(2)
    if args.c:
        sys.stdout.write(next(gen_c(fx)[0] for fx in fixtures if fx.name == args.c))
        return
    if args.only:
        fixtures = [fx for fx in fixtures if fx.name in args.only]
    if args.keep:
        os.makedirs(args.keep, exist_ok=True)
        results = run_all(fixtures, os.path.abspath(args.keep))
    else:
        with tempfile.TemporaryDirectory(prefix="measure-layout.") as workdir:
            results = run_all(fixtures, workdir)
    by = {(r["fixture"], r["target"], r["compiler"]): r for r in results}
    text = md_text(fixtures, by, results)
    if args.json:
        write_file(args.json, json.dumps(results, indent=1))
    if args.expect:
        write_file(args.expect, expect_text(fixtures, by))
    if args.md:
        write_file(args.md, text)
    else:
        sys.stdout.write(text)


if __name__ == "__main__":
    main()
