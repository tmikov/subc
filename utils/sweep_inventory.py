"""
sweep_inventory.py - what subc must have asserted about a preprocessed text, from Clang's own
JSON AST of the text (`-Xclang -ast-dump=json`), and what of it subc's output lacks.

Used by utils/sweep_parse.py; not a program. It needs Python 3.8 or later.

The inventory has the declarations at file scope and the ones inside their records:
- each structure, union and enumeration tag with a definition, and each typedef name: a `sizeof`
  and an `_Alignof` assertion; for the tag of an enumeration, its signedness;
- each enumeration constant: a value assertion and a type assertion;
- each named member of a record that a tag, a typedef name, a path of members or an object
  reaches, through atomic types too: an `offsetof` assertion and one of its type, or for a
  bit-field its group of objects, with the width and the type of the AST;
- each typedef name: an assertion of its type;
- each object and function: a declaration of it with its type, but for an `overloadable` function.
A type in which the AST has an unnamed structure, union or enumeration cannot be written in C, nor
one with `noreturn`, but for that of a function type itself, which is written without it: a member
of one needs no assertion of its type, a typedef name, an object or a function the one that it is
there. What Clang declares itself is not in the inventory. The AST does not tell a tag, or a
constant, declared in a prototype from one of file scope, nor a typedef name of an incomplete type
or a function type from another: compare() gives for each thing that is missing a question to
Clang, which excuses it if no later declaration can name it. For a type, the question is whether
the type as the AST spells it is the one declared: it is not if a tag in it is of a prototype. For
the signedness of an enumeration, whether each constant without a value is greater than the one
before it: it is not if Clang wrapped it, and then subc asserts no signedness.

The compilers only find a declared type wrong if it is not compatible with the right one. So each
type that subc writes is also compared with that of the declaration in the AST, word by word, as
both are spelled with the typedef names of the declaration (see Inventory.same_type()).

A record without a tag is known in the AST's spelling of a member's type by its location only:
`struct (unnamed struct at FILE:LINE:COL)`. renumbered() gives each line of a text its own number,
so that no two records have the same location.
"""

import bisect
import json
import re

import reference_compilers as rc

# The name of the file in the line markers of renumbered().
FILE = "text"
MARKER_RE = re.compile(r'#[ \t]*(?:line[ \t]+)?\d+'
                       r'(?:[ \t]+"(?:\\.|[^"\\])*"((?:[ \t]+\d+)*))?[ \t]*$')
# An unnamed structure, union or enumeration in the spelling of a type.
UNNAMED = r"\((?:unnamed|anonymous)(?: struct| union| enum)? at "
# A type whose specifiers are an unnamed structure or union: its place and the declarator.
UNNAMED_RE = re.compile(r"(?:(?:const|volatile) )*(?:struct|union) (?:[^() ]+::)*"
                        + UNNAMED + r"[^\n]*?:(\d+):(\d+)\)(.*)$")
# A type whose specifiers may be a typedef name: the name and the declarator.
NAME_RE = re.compile(r"(?:(?:const|volatile) )*([^\W\d][\w$]*)(.*)$")
# The start of a declarator that is a pointer.
POINTER_RE = re.compile(r"\*(?: ?(?:const|volatile|restrict)\b)* ?")
# The start of an atomic type: `(` and what it wraps follow.
ATOMIC_RE = re.compile(r"(?:(?:const|volatile) )*_Atomic(?=\()")
# The nodes of types through which a type is no record nor leads to one that can be named.
OPAQUE_TYPES = {"BlockPointerType", "FunctionProtoType", "FunctionNoProtoType", "VectorType",
                "ExtVectorType", "ComplexType", "BuiltinType", "EnumType"}
# The structure of `va_list`, which has no name in C.
VA_LIST_TAG = "struct __va_list_tag"
# What the spelling of the type of a function that does not return has after its parameters.
NORETURN = " __attribute__((noreturn))"
# What Clang writes before the type of a parameter, a block that its function does not keep; subc's
# types do not have it.
NOESCAPE = "__attribute__((noescape)) "
# A `typeof` in the spelling of a type, which stands for a type that it does not tell.
TYPEOF_RE = re.compile(r"\b(?:__)?typeof(?:__|_unqual)? ?\(")
# An unnamed structure, union or enumeration in the spelling of a type, but for the keyword.
PLACE_RE = re.compile(r"(?:[^() ]+::)*" + UNNAMED + r"[^\n]*?:\d+:\d+\)")
# Where parentheses of a declarator open in the spelling of a type: no parameter starts so.
DECLARATOR_RE = re.compile(r"(?<![\w$])\((?=[(\[*^])")
# A tag in the spelling of a type.
TAG_RE = re.compile(r"\b(struct|union|enum) [\w$]+")
# The words and the punctuation of the spelling of a type.
TOKEN_RE = re.compile(r"[\w$]+|\.\.\.|\S")
# A question that excuses nothing.
NO_QUESTION = '_Static_assert(1, "");'
# What Clang says of a question about something no declaration at the end of the text can name.
NO_SIZE = re.compile(r"invalid application of 'sizeof' to (?:an incomplete|a function|a void) type")
NO_CONSTANT = re.compile(r"use of undeclared identifier")
NO_SIGNEDNESS = re.compile("static assertion failed|" + NO_SIZE.pattern)
NO_MEMBER = re.compile(r"offsetof of incomplete type|no member named")
NO_SUCH_TYPE = re.compile(r"static assertion failed|conflicting types for|with a different type"
                          r"|incomplete definition of type|no member named")


class InventoryError(Exception):
    """The AST is not what this module can read."""


def renumbered(text):
    """The text with its line markers changed so that each line has its own number, in one file.
    A marker keeps the flag that says its lines are a system header's."""
    lines = text.split("\n")
    for i, line in enumerate(lines):
        m = MARKER_RE.match(line) if line.startswith("#") else None
        if m:
            system = "3" in (m.group(1) or "").split()
            lines[i] = f'# {i + 2} "{FILE}"' + (" 3" if system else "") if '"' in line else ""
    return "\n".join(lines)


def closing(text, start):
    """The index of the parenthesis that closes the one at start."""
    depth = 0
    for end in range(start, len(text)):
        depth += (text[end] == "(") - (text[end] == ")")
        if depth == 0:
            return end
    raise InventoryError(f"no closing parenthesis in the type {text}")


def steps_of(declarator):
    """What leads from a type to the one its specifiers name, `[0]` for an array and `*` for a
    pointer, from the outermost, as in the paths of subc's messages (whose `@`, for an atomic type,
    is never in a declarator); None if there is anything else, a function or a block pointer.
    declarator is what follows the specifiers."""
    text = declarator.strip()
    m = POINTER_RE.match(text)
    if m:
        inner = steps_of(text[m.end():])
        return None if inner is None else inner + "*"
    inner = ""
    if text.startswith("("):
        end = closing(text, 0)
        inner, text = steps_of(text[1:end]), text[end + 1:]
    if inner is None or not re.fullmatch(r"(?:\[\d*\])*", text):
        return None
    return inner + "[0]" * text.count("[")


def with_known_bounds(text):
    """The spelling of a type with `[*]` for each bound that is no constant."""
    out, start, depth = [], 0, 0
    for i, c in enumerate(text):
        if c == "[":
            depth += 1
            if depth == 1:
                out.append(text[start:i])
                start = i
        elif c == "]":
            depth -= 1
            if depth == 0:
                bound = text[start:i + 1]
                out.append(bound if re.fullmatch(r"\[(?:\d*|\*)\]", bound) else "[*]")
                start = i + 1
    return "".join(out) + text[start:]


def without_parentheses(text):
    """The spelling of a type without the parentheses of a declarator that change nothing, which
    the AST keeps and subc does not: `char (*)` is `char *`."""
    at = 0
    while True:
        m = DECLARATOR_RE.search(text, at)
        if not m:
            return text
        start, at = m.start(), m.start() + 1
        end = closing(text, start)
        # Those around a pointer are needed before the bound or the parameters that follow.
        if text[start + 1] in "([" or text[end + 1:].lstrip()[:1] not in ("(", "["):
            text = text[:start] + text[start + 1:end] + text[end + 1:]
            at = start


def spelling(spelled):
    """The type of a declaration, from its spelling in the AST, as subc writes types: `struct
    (unnamed)` for a structure without a tag. A `typeof` that the AST does not resolve, one inside
    another type, stays in it: subc writes the type that it stands for, so that the two differ, and
    a type that cannot be compared is never taken for the same."""
    text = spelled["qualType"]
    if TYPEOF_RE.search(text):
        text = spelled.get("desugaredQualType", text)
    text = with_known_bounds(PLACE_RE.sub("(unnamed)", text.replace(NOESCAPE, "")))
    text = without_parentheses(text)
    return text.replace(VA_LIST_TAG, rc.reached("__builtin_va_list", "[0]", True))


def is_c(text):
    """Whether a type from spelling() can be written in C."""
    return "(unnamed)" not in text and NORETURN not in text


def without_own_noreturn(text):
    """A type from spelling() without the `noreturn` of the function type that it is: the one after
    the parameters that are the closest to where the name would be."""
    at = text.find("(")
    while at >= 0 and text.endswith("_Atomic", 0, at):
        at = text.find("(", closing(text, at) + 1)
    while at >= 0 and text[at + 1:at + 2] in ("*", "^"):
        # The parameters are in these parentheses, or it is no function type but a pointer.
        at = text.find("(", at + 1, closing(text, at))
    if at < 0:
        return text
    end = closing(text, at) + 1
    return text[:end] + text[end + len(NORETURN):] if text.startswith(NORETURN, end) else text


def compatible(what, ty):
    """The question whether what, a type in C, is the type ty."""
    return f'_Static_assert(__builtin_types_compatible_p({what}, {ty}), "");'


class Field:
    """A member of a record; its name is None for an anonymous structure or union."""

    def __init__(self, name, width, spelled, record=None, steps=""):
        self.name = name
        self.width = width  # of a bit-field, else None
        self.type = spelling(spelled)
        # The unnamed Record that it is of, or an array or an atomic type of, else None.
        self.record = record
        self.steps = steps  # `[0]` for each dimension of the array, `@` for the atomic type


class Record:
    """A structure or union with a definition."""

    def __init__(self, tag):
        self.tag = tag  # `struct S`, or None
        self.fields = []  # but the unnamed bit-fields

    def members(self):
        """The named members, those of the anonymous ones among them."""
        for f in self.fields:
            if f.name is not None:
                yield f
            else:
                yield from f.record.members()


class Declared:
    """A typedef name, an object or a function."""

    def __init__(self, type, question, is_builtin=False):
        self.type = type  # from spelling()
        # A line of C that is wrong if the type cannot be named, or None if it cannot be written.
        self.question = question
        self.is_builtin = is_builtin  # whether it is a function that Clang knows


class Missing:
    """Something of the inventory that subc's output lacks."""

    def __init__(self, text, question, excuse):
        self.text = text  # what is missing, for the messages
        self.question = question  # a line of C, an error to Clang if nothing can name it
        self.excuse = excuse  # matches that error


class Inventory:
    """What subc must have asserted about a text."""

    def __init__(self, ast, text):
        """ast is Clang's JSON output for text, the text of renumbered() as bytes. Raise
        InventoryError if it cannot be read."""
        self.records = []  # every Record, in the order of the text
        self.tagged = {}  # {`struct S`: [Record]}: more than one if prototypes have their own
        # {`enum E` with a definition: a line of C that is wrong if a constant of it wrapped}
        self.enums = {}
        # {name: (the unnamed Record that it leads to, or None, by which steps)}
        self.typedefs = {}
        self.objects = {}  # the same of the objects
        self.declared = {}  # {the name of a typedef, an object or a function: Declared}
        # The `struct T` with which the AST spells a structure without a tag, after the first
        # typedef name of it; the same for unions and enumerations.
        self.pseudo_tags = set()
        # {a typedef name: the words of its type}, if that is a name too, of whatever kind
        self.names = {}
        self.constants = []
        self.by_id = {}  # {the id of a record's node: Record}
        self.by_place = {}  # {"LINE:COL": Record} of the unnamed ones
        self.line_starts = [0] + [m.end() for m in re.finditer(b"\n", text)]
        try:
            nodes = json.loads(ast)["inner"]
            for node in nodes:
                self.declaration(node)
        except (ValueError, KeyError, TypeError, AttributeError, IndexError, RecursionError) as e:
            raise InventoryError(f"{type(e).__name__}: {e}")
        self.places = self.reach()  # {Field: (type name, path)}

    def declaration(self, node):
        """Take a declaration at file scope or inside a record."""
        if node.get("isImplicit"):
            return
        kind = node.get("kind")
        if kind == "RecordDecl" and node.get("completeDefinition"):
            self.record(node)
        elif kind == "EnumDecl":
            constants = [c["name"] for c in node.get("inner", [])
                         if c.get("kind") == "EnumConstantDecl"]
            self.constants += constants
            if constants and "name" in node:
                self.enums[f"enum {node['name']}"] = self.wrap_question(node)
        elif kind == "TypedefDecl":
            name = node["name"]
            self.typedefs.setdefault(name, self.type_node(node))
            ty = spelling(node["type"])
            unnamed = self.has_unnamed(node)
            if unnamed and re.fullmatch(r"(?:struct|union|enum) " + re.escape(name), ty):
                self.pseudo_tags.add(ty)
            if re.fullmatch(r"[\w$]+(?: [\w$]+)*", ty):
                self.names.setdefault(name, ty.split())
            written = without_own_noreturn(ty)
            self.declared.setdefault(name, Declared(
                ty, None if unnamed or not is_c(written) else compatible(name, written)))
        elif kind in ("VarDecl", "FunctionDecl"):
            name = node["name"]
            ty = spelling(node["type"])
            attributes = [c.get("kind") for c in node.get("inner", [])]
            if kind == "VarDecl":
                self.objects.setdefault(name, self.type_text(node["type"]))
            elif "OverloadableAttr" in attributes:
                return
            thread = "_Thread_local " if "tls" in node else ""
            written = without_own_noreturn(ty)
            self.declared[name] = Declared(
                ty, f"extern {thread}__typeof__({written}) {name};" if is_c(written) else None,
                "BuiltinAttr" in attributes)

    @staticmethod
    def wrap_question(node):
        """The question whether the constants without a value of an enumeration are each greater
        than the one before."""
        constants = [(c["name"], any(not i.get("kind", "").endswith(("Attr", "Comment"))
                                     for i in c.get("inner", [])))
                     for c in node["inner"] if c.get("kind") == "EnumConstantDecl"]
        greater = "".join(f" && ({name}) > ({before})" for (before, _), (name, has_value)
                          in zip(constants, constants[1:]) if not has_value)
        return f'_Static_assert(sizeof(enum {node["name"]}) >= 0{greater}, "");'

    def record(self, node):
        """Take the definition of a structure or union."""
        record = Record(f"{node['tagUsed']} {node['name']}" if "name" in node else None)
        self.records.append(record)
        self.by_id[node["id"]] = record
        if record.tag is not None:
            self.tagged.setdefault(record.tag, []).append(record)
        else:
            offset = node["loc"]["offset"]
            line = bisect.bisect_right(self.line_starts, offset)
            self.by_place[f"{line}:{offset - self.line_starts[line - 1] + 1}"] = record
        for child in node.get("inner", []):
            if child.get("kind") != "FieldDecl":
                self.declaration(child)
                continue
            name = child.get("name")
            if child.get("isBitfield"):
                if name is not None:
                    record.fields.append(Field(name, self.width(child), child["type"]))
                continue
            of, steps = self.type_text(child["type"])
            if name is None and (of is None or steps):
                raise InventoryError(f"a member without a name, of type {child['type']}")
            if "*" in steps:
                of, steps = None, ""  # no path of members goes through a pointer
            record.fields.append(Field(name, None, child["type"], of, steps))

    @staticmethod
    def width(node):
        """The width of a bit-field: the value of the first expression under it."""
        for child in node.get("inner", []):
            if child.get("kind") == "ConstantExpr":
                return int(child["value"])
        raise InventoryError(f"the bit-field {node['name']} has no width")

    def type_text(self, spelled):
        """(the unnamed Record a type leads to, or None, by which steps), from the spelling of the
        type, the only thing the AST has of that of a member or an object."""
        return self.leads_to(spelled.get("desugaredQualType", spelled["qualType"]))

    def leads_to(self, text):
        """type_text() of the text of a spelling."""
        m = ATOMIC_RE.match(text)
        if m:
            end = closing(text, m.end())
            steps = steps_of(text[end + 1:])
            record, more = self.leads_to(text[m.end() + 1:end])
            return (None, "") if steps is None or record is None else (record, steps + "@" + more)
        m = UNNAMED_RE.match(text)
        if m:
            steps = steps_of(m.group(3))
            if steps is None:
                return None, ""
            record = self.by_place.get(f"{m.group(1)}:{m.group(2)}")
            if record is None:
                raise InventoryError(f"no record at the place of the type {text}")
            return record, steps
        m = NAME_RE.match(text)
        if m and m.group(1) in self.typedefs:
            steps = steps_of(m.group(2))
            record, more = self.typedefs[m.group(1)]
            if steps is not None and record is not None:
                return record, steps + more
        return None, ""

    def type_node(self, node):
        """The same of a typedef's type, from the nodes under it."""
        steps = ""
        while True:
            types = [c for c in node.get("inner", []) if c.get("kind", "").endswith("Type")]
            if not types:
                return None, ""
            node = types[-1]
            kind = node["kind"]
            if kind in OPAQUE_TYPES:
                return None, ""
            if kind == "PointerType":
                steps += "*"
            if kind == "AtomicType":
                steps += "@"
            if kind.endswith("ArrayType"):
                steps += "[0]"
            if kind == "RecordType":
                record = self.by_id.get(node["decl"]["id"])
                return (record, steps) if record is not None and record.tag is None \
                    else (None, "")

    def has_unnamed(self, node):
        """Whether the type of a typedef has an unnamed structure, union or enumeration in it, not
        counting what another typedef name stands for. The spelling does not always tell: it calls
        one that a typedef names `struct T`, though that is no C."""
        return any((c["kind"] in ("RecordType", "EnumType") and not c["decl"].get("name"))
                   or self.has_unnamed(c) for c in node.get("inner", [])
                   if c.get("kind", "").endswith("Type") and c["kind"] != "TypedefType")

    def reach(self):
        """{Field: (name, path)} of each named member that something can name, as in subc's
        messages: the first name is that of a tag, a typedef or an object."""
        places = {}
        queue = [(r, tag, "") for tag, records in self.tagged.items() for r in records]
        done = {r for r, _, _ in queue}

        def add(record, name, prefix):
            """Reach a record, if nothing has."""
            if record is not None and record not in done:
                done.add(record)
                queue.append((record, name, prefix))

        def drain():
            """Reach the members of the records in the queue, and what they lead to."""
            for record, name, prefix in queue:  # it grows
                for f in record.members():
                    places[f] = (name, prefix + f.name)
                    add(f.record, name, f"{prefix}{f.name}{f.steps}.")
            queue.clear()

        for name, (record, steps) in self.typedefs.items():
            if not steps:
                add(record, name, "")
        drain()
        # What only `__typeof__` names.
        for name, (record, steps) in list(self.typedefs.items()) + list(self.objects.items()):
            add(record, name, steps and steps + ".")
            drain()
        return places

    def unnameable(self):
        """(the names of the members, those of the bit-fields) that are in records nothing
        names."""
        fields = [f for r in self.records for f in r.fields
                  if f.name is not None and f not in self.places]
        return ([f.name for f in fields if f.width is None],
                [f.name for f in fields if f.width is not None])

    def find(self, name, path):
        """The Fields that a path of members names in what name does, as subc's messages have
        them."""
        m = rc.STEPS_RE.fullmatch(path)
        steps, path = m.groups() if m else ("", path)
        if name in self.typedefs or name in self.objects:
            record, own = self.typedefs.get(name) or self.objects[name]
            records = [record] if own == steps else []
        else:
            records = self.tagged.get(name, []) if not steps else []
        fields = []
        for part in re.sub(r"\[0\]|@", "", path).split("."):
            fields = [f for r in records if r is not None for f in r.members() if f.name == part]
            records = [f.record for f in fields]
        return fields

    def type_in_c(self, name, path):
        """(the type in C that name and the start of path stand for, the rest of the path)."""
        ways = rc.places(name, path)
        return ways[-1 if name in self.objects else 0]

    def same_type(self, found, wanted, is_builtin=False):
        """Whether a type that subc wrote is the one of the AST, from spelling(), whose words must
        be the same, but for two ways of the AST. It spells a structure without a tag by its first
        typedef name, `struct T`. And to a function that Clang knows (is_builtin) it gives Clang's
        own type, without `restrict`, and with `unsigned long` for `size_t` and the like: both
        types are compared without it, and with what a typedef name of a name stands for."""
        if "(unnamed)" in found and "(unnamed)" not in wanted:
            wanted = TAG_RE.sub(lambda m: f"{m.group(1)} (unnamed)"
                                if m.group() in self.pseudo_tags else m.group(), wanted)
        found, wanted = TOKEN_RE.findall(found), TOKEN_RE.findall(wanted)
        return found == wanted or \
            is_builtin and self.underlying(found) == self.underlying(wanted)

    def underlying(self, tokens):
        """The words of a type without `restrict`, and for each typedef name in them that stands for
        a name, that one, as far as that goes."""
        out = []
        pending = tokens[::-1]
        while pending:
            token = pending.pop()
            if token in self.names and out[-1:] not in (["struct"], ["union"], ["enum"]):
                pending += self.names[token][::-1]
            elif token != "restrict":
                out.append(token)
        return out

    def compare(self, asserts, bit_fields):
        """Compare the inventory with subc's assertions, {message: the declared type it is about, or
        None}, and with its BitFields. Return ([Missing], [what subc says of a bit-field and the
        AST does not], [what has another type in the AST], [what subc names and the AST does not
        have])."""
        messages = set(asserts)
        missing, wrong, different, unknown = [], [], [], []
        known = set()

        def compare_type(what, found, wanted, is_builtin=False):
            """Compare the type of what that subc wrote with those that the AST may have."""
            if not any(self.same_type(found, w, is_builtin) for w in wanted):
                different.append(f"{what}: {found}, but Clang's AST has {wanted[0]}")

        def require(wanted, question, excuse):
            """Require the assertions with the messages wanted."""
            known.update(wanted)
            missing.extend(Missing(f"no assertion {m}", question, excuse)
                           for m in wanted if m not in messages)

        for name in list(self.tagged) + list(self.enums) + list(self.typedefs):
            require([f"sizeof {name}", f"_Alignof {name}"],
                    f'_Static_assert(sizeof({name}) >= 0, "");', NO_SIZE)
        for name, question in self.enums.items():
            signed, own = f"clang: signedness {name}", f"signedness {name}"
            require([signed if signed in messages else own], question, NO_SIGNEDNESS)
        for name, d in self.declared.items():
            typed, present = f"type {name}", f"name {name}"
            known.update((typed, present))
            message = next((m for m in (typed, present) if m in messages), None)
            if message is not None:
                compare_type(message, asserts[message], [d.type], d.is_builtin)
            if message is None:
                missing.append(Missing(f"no assertion {typed if d.question else present}",
                                       NO_QUESTION, NO_SUCH_TYPE))
            elif message == present and d.question:
                missing.append(Missing(f"no assertion {typed}", d.question, NO_SUCH_TYPE))
        for name in self.constants:
            question = f'_Static_assert(({name}) == ({name}), "");'
            value, own = f"clang: value {name}", f"value {name}"
            require([value if value in messages else own], question, NO_CONSTANT)
            typed = [f"{mark}type {name}" for mark in ("", "c23: ", "clang: ", "clang23: ")]
            require([next((m for m in typed if m in messages), typed[0])], question, NO_CONSTANT)

        found, typed = set(), set()  # the Fields with a place and those with a type
        for m in messages - known:
            kind, _, what = m.partition(" ")
            name, _, path = what.rpartition(" ")
            if kind in ("offsetof", "type") and name:
                fields = [f for f in self.find(name, path) if f.width is None]
                (found if kind == "offsetof" else typed).update(fields)
                if not fields:
                    unknown.append(m)
                elif kind == "type":
                    compare_type(m, asserts[m], [f.type for f in fields])
            else:
                unknown.append(m)
        for b in bit_fields:
            fields = [f for f in self.find(b.record, b.path) if f.width is not None]
            found.update(fields)
            if not fields:
                unknown.append(b.message())
                continue
            compare_type(b.message(), b.type, [f.type for f in fields])
            if all(f.width != b.width for f in fields):
                wrong.append(f"{b.message()}: subc gives it {b.width} bits, Clang's AST "
                             f"{fields[0].width}")
            elif b.missing_bits():
                wrong.append(f"{b.message()}: no object of its value "
                             + ", ".join(f"1 << {i}" for i in b.missing_bits()[:8]))
        for f, (name, path) in self.places.items():
            ty, member = self.type_in_c(name, path)
            if f not in found:
                what = f"assertion offsetof {name} {path}" if f.width is None else \
                    f"objects of the bit-field {name} {path}"
                missing.append(Missing(
                    f"no {what}", f'_Static_assert(__builtin_offsetof({ty}, {member}) >= 0, "");',
                    NO_MEMBER))
            if f.width is None and is_c(f.type) and f not in typed:
                missing.append(Missing(
                    f"no assertion type {name} {path}",
                    compatible(f"__typeof__((({ty} *)0)->{member})", f.type), NO_SUCH_TYPE))
        return missing, wrong, different, sorted(unknown)
