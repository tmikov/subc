"""
sweep_inventory.py - what subc must have asserted about a preprocessed text, from Clang's own
JSON AST of the text (`-Xclang -ast-dump=json`), and what of it subc's output lacks.

Used by utils/sweep_parse.py; not a program. It needs Python 3.8 or later.

The inventory has the declarations at file scope and the ones inside their records:
- each structure, union and enumeration tag with a definition, and each typedef name: a `sizeof`
  and an `_Alignof` assertion; for the tag of an enumeration, its signedness;
- each enumeration constant: a value assertion, and a type assertion for each typing rule;
- each named member of a record that a tag, a typedef name, a path of members or an object
  reaches: an `offsetof` assertion and one of its type, or for a bit-field its group of objects,
  with the width and the type of the AST;
- each typedef name: an assertion of its type;
- each object and function: a declaration of it with its type, but for an `overloadable` function.
A type in which the AST has an unnamed structure, union or enumeration needs no assertion. What
Clang declares itself is not in the inventory. The AST does not tell a tag, or a constant, declared
in a prototype from one of file scope, nor a typedef name of an incomplete type or a function type
from another: compare() gives for each thing that is missing a question to Clang, which excuses
it if no later declaration can name it. For a type, the question is whether the type as the AST
spells it is the one declared: it is not if a tag in it is of a prototype.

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
# The nodes of types through which a type is no record nor leads to one that can be named.
OPAQUE_TYPES = {"BlockPointerType", "FunctionProtoType", "FunctionNoProtoType", "VectorType",
                "ExtVectorType", "ComplexType", "AtomicType", "BuiltinType", "EnumType"}
# The structure of `va_list`, which has no name in C.
VA_LIST_TAG = "struct __va_list_tag"
# What Clang says of a question about something no declaration at the end of the text can name.
NO_SIZE = re.compile(r"invalid application of 'sizeof' to (?:an incomplete|a function|a void) type")
NO_CONSTANT = re.compile(r"use of undeclared identifier")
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


def steps_of(declarator):
    """What leads from a type to the one its specifiers name, `[0]` for an array and `*` for a
    pointer, from the outermost, as in the paths of subc's messages; None if there is anything
    else, a function or a block pointer. declarator is what follows the specifiers."""
    text = declarator.strip()
    m = POINTER_RE.match(text)
    if m:
        inner = steps_of(text[m.end():])
        return None if inner is None else inner + "*"
    inner = ""
    if text.startswith("("):
        depth = 0
        for end, c in enumerate(text):
            depth += (c == "(") - (c == ")")
            if depth == 0:
                break
        inner, text = steps_of(text[1:end]), text[end + 1:]
    if inner is None or not re.fullmatch(r"(?:\[\d*\])*", text):
        return None
    return inner + "[0]" * text.count("[")


def nameable(spelled):
    """The type of a declaration as C, from its spelling in the AST, or None if it has an
    unnamed structure, union or enumeration in it."""
    text = spelled["qualType"]
    if re.search(UNNAMED, text if "typeof" not in text else
                 text + spelled.get("desugaredQualType", "")):
        return None
    return text.replace(VA_LIST_TAG, rc.reached("__builtin_va_list", "[0]", True))


def compatible(what, ty):
    """The question whether what, a type in C, is the type ty."""
    return f'_Static_assert(__builtin_types_compatible_p({what}, {ty}), "");'


class Field:
    """A member of a record; its name is None for an anonymous structure or union."""

    def __init__(self, name, width, spelled, record=None, steps=""):
        self.name = name
        self.width = width  # of a bit-field, else None
        self.type = nameable(spelled)  # its type in C, or None if it has no name
        self.spellings = set(spelled.values())  # the type as the AST has it
        self.record = record  # the unnamed Record it is of, or an array of, else None
        self.steps = steps  # `[0]` for each dimension of that array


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
        self.enums = []  # the `enum E` with a definition
        # {name: (the unnamed Record that it leads to, or None, by which steps)}
        self.typedefs = {}
        self.objects = {}  # the same of the objects
        # {the name of a typedef, an object or a function: a line of C that is wrong if the AST's
        # type of it cannot be named, or None if it need not be}
        self.typed = {}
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
                self.enums.append(f"enum {node['name']}")
        elif kind == "TypedefDecl":
            name = node["name"]
            self.typedefs.setdefault(name, self.type_node(node))
            ty = None if self.has_unnamed(node) else nameable(node["type"])
            self.typed.setdefault(name, ty and compatible(name, ty))
        elif kind in ("VarDecl", "FunctionDecl"):
            name = node["name"]
            ty = nameable(node["type"])
            if kind == "VarDecl":
                self.objects.setdefault(name, self.type_text(node["type"]))
            elif any(c.get("kind") == "OverloadableAttr" for c in node.get("inner", [])):
                return
            thread = "_Thread_local " if "tls" in node else ""
            self.typed[name] = ty and f"extern {thread}__typeof__({ty}) {name};"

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
        text = spelled.get("desugaredQualType", spelled["qualType"])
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
        for part in path.replace("[0]", "").split("."):
            fields = [f for r in records if r is not None for f in r.members() if f.name == part]
            records = [f.record for f in fields]
        return fields

    def type_in_c(self, name, path):
        """(the type in C that name and the start of path stand for, the rest of the path)."""
        ways = rc.places(name, path)
        return ways[-1 if name in self.objects else 0]

    def compare(self, messages, bit_fields):
        """Compare the inventory with the messages of subc's assertions and with its BitFields.
        Return ([Missing], [what subc says of a bit-field and the AST does not], [what subc names
        and the AST does not have])."""
        messages = set(messages)
        missing, wrong, unknown = [], [], []
        known = set()

        def require(wanted, question, excuse):
            """Require the assertions with the messages wanted."""
            known.update(wanted)
            missing.extend(Missing(f"no assertion {m}", question, excuse)
                           for m in wanted if m not in messages)

        for name in list(self.tagged) + self.enums + list(self.typedefs):
            require([f"sizeof {name}", f"_Alignof {name}"],
                    f'_Static_assert(sizeof({name}) >= 0, "");', NO_SIZE)
        for name in self.enums:
            require([f"signedness {name}"], f'_Static_assert(sizeof({name}) >= 0, "");', NO_SIZE)
        for name, question in self.typed.items():
            known.add(f"type {name}")
            if question:
                require([f"type {name}"], question, NO_SUCH_TYPE)
        for name in self.constants:
            question = f'_Static_assert(({name}) == ({name}), "");'
            value, own = f"clang: value {name}", f"value {name}"
            require([value if value in messages else own], question, NO_CONSTANT)
            by_rule = [f"clang18: type {name}", f"clang23: type {name}"]
            require(by_rule if messages.intersection(by_rule) else [f"clang: type {name}"],
                    question, NO_CONSTANT)

        found, typed = set(), set()  # the Fields with a place and those with a type
        for m in messages - known:
            kind, _, what = m.partition(" ")
            name, _, path = what.rpartition(" ")
            if kind in ("offsetof", "type") and name:
                fields = [f for f in self.find(name, path) if f.width is None]
                (found if kind == "offsetof" else typed).update(fields)
                if not fields:
                    unknown.append(m)
            else:
                unknown.append(m)
        for b in bit_fields:
            fields = [f for f in self.find(b.record, b.path) if f.width is not None]
            found.update(fields)
            if not fields:
                unknown.append(b.message())
            elif all(f.width != b.width for f in fields):
                wrong.append(f"{b.message()}: subc gives it {b.width} bits, Clang's AST "
                             f"{fields[0].width}")
            elif all(b.type != f.type and b.type not in f.spellings for f in fields):
                wrong.append(f"{b.message()}: subc gives it the type {b.type}, Clang's AST "
                             f"{fields[0].type}")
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
            if f.width is None and f.type is not None and f not in typed:
                missing.append(Missing(
                    f"no assertion type {name} {path}",
                    compatible(f"__typeof__((({ty} *)0)->{member})", f.type), NO_SUCH_TYPE))
        return missing, wrong, sorted(unknown)
