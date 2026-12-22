"""
sweep_inventory.py - what subc must have asserted about a preprocessed text, from Clang's own
JSON AST of the text (`-Xclang -ast-dump=json`), and what of it subc's output lacks.

Used by utils/sweep_parse.py; not a program. It needs Python 3.8 or later.

The inventory has the declarations at file scope and the ones inside their records:
- each structure, union and enumeration tag with a definition, and each typedef name: a `sizeof`
  and an `_Alignof` assertion;
- each enumeration constant: a value assertion, and a type assertion for each typing rule;
- each named member of a record that a tag, a typedef name or a path of members reaches: an
  `offsetof` assertion, or for a bit-field its group of objects, with the width of the AST.
What Clang declares itself is not in it. The AST does not tell a tag, or a constant, declared in a
prototype from one of file scope, nor a typedef name of an incomplete type or a function type
from another: compare() gives for each thing that is missing a question to Clang, which excuses
it if no later declaration can name it.

A record without a tag is known in the AST's spelling of a member's type by its location only:
`struct (unnamed struct at FILE:LINE:COL)`. renumbered() gives each line of a text its own number,
so that no two records have the same location.
"""

import bisect
import json
import re

# The name of the file in the line markers of renumbered().
FILE = "text"
MARKER_RE = re.compile(r'#[ \t]*(?:line[ \t]+)?\d+'
                       r'(?:[ \t]+"(?:\\.|[^"\\])*"((?:[ \t]+\d+)*))?[ \t]*$')
# A type that is an unnamed structure or union, or an array of them.
UNNAMED_RE = re.compile(r"(?:(?:const|volatile) )*(?:struct|union) (?:[^() ]+::)*"
                        r"\((?:unnamed|anonymous)(?: struct| union)? at .*:(\d+):(\d+)\)"
                        r"((?:\[\d*\])*)$")
# A type that is a typedef name, or an array of it.
NAME_RE = re.compile(r"(?:(?:const|volatile) )*([^\W\d][\w$]*)((?:\[\d*\])*)$")
# The nodes of types through which a type is no record nor an array of them.
OPAQUE_TYPES = {"PointerType", "BlockPointerType", "FunctionProtoType", "FunctionNoProtoType",
                "VectorType", "ExtVectorType", "ComplexType", "AtomicType", "BuiltinType",
                "EnumType"}
# What Clang says of a question about something no declaration at the end of the text can name.
NO_SIZE = re.compile(r"invalid application of 'sizeof' to (?:an incomplete|a function|a void) type")
NO_CONSTANT = re.compile(r"use of undeclared identifier")
NO_MEMBER = re.compile(r"offsetof of incomplete type|no member named")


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


class Field:
    """A member of a record; its name is None for an anonymous structure or union."""

    def __init__(self, name, width, record, dims):
        self.name = name
        self.width = width  # of a bit-field, else None
        self.record = record  # the unnamed Record it is of, or an array of, else None
        self.dims = dims  # the dimensions of that array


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
        self.typedefs = {}  # {name: (the unnamed Record it is of, or an array of, or None, dims)}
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
            self.typedefs.setdefault(node["name"], self.type_node(node))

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
                    record.fields.append(Field(name, self.width(child), None, 0))
                continue
            of, dims = self.type_text(child["type"])
            if name is None and (of is None or dims != 0):
                raise InventoryError(f"a member without a name, of type {child['type']}")
            record.fields.append(Field(name, None, of, dims))

    @staticmethod
    def width(node):
        """The width of a bit-field: the value of the first expression under it."""
        for child in node.get("inner", []):
            if child.get("kind") == "ConstantExpr":
                return int(child["value"])
        raise InventoryError(f"the bit-field {node['name']} has no width")

    def type_text(self, spelled):
        """(the unnamed Record a member's type is, or is an array of, or None, the dimensions),
        from its spelling, the only thing the AST has of it."""
        text = spelled.get("desugaredQualType", spelled["qualType"])
        m = UNNAMED_RE.match(text)
        if m:
            record = self.by_place.get(f"{m.group(1)}:{m.group(2)}")
            if record is None:
                raise InventoryError(f"no record at the place of the type {text}")
            return record, m.group(3).count("[")
        m = NAME_RE.match(text)
        if m and m.group(1) in self.typedefs:
            record, dims = self.typedefs[m.group(1)]
            return record, dims + m.group(2).count("[")
        return None, 0

    def type_node(self, node):
        """The same of a typedef's type, from the nodes under it."""
        dims = 0
        while True:
            types = [c for c in node.get("inner", []) if c.get("kind", "").endswith("Type")]
            if not types:
                return None, 0
            node = types[-1]
            kind = node["kind"]
            if kind in OPAQUE_TYPES:
                return None, 0
            if kind.endswith("ArrayType"):
                dims += 1
            if kind == "RecordType":
                record = self.by_id.get(node["decl"]["id"])
                return (record, dims) if record is not None and record.tag is None else (None, 0)

    def reach(self):
        """{Field: (type name, path)} of each named member that something can name."""
        places = {}
        queue = [(r, tag, "") for tag, records in self.tagged.items() for r in records]
        done = {r for r, _, _ in queue}
        for name, (record, dims) in self.typedefs.items():
            if record is not None and dims == 0 and record not in done:
                done.add(record)
                queue.append((record, name, ""))
        for record, name, prefix in queue:  # it grows
            for f in record.members():
                places[f] = (name, prefix + f.name)
                if f.record is not None and f.record not in done:
                    done.add(f.record)
                    queue.append((f.record, name, f"{prefix}{f.name}{'[0]' * f.dims}."))
        return places

    def unnameable(self):
        """(the names of the members, those of the bit-fields) that are in records nothing
        names."""
        fields = [f for r in self.records for f in r.fields
                  if f.name is not None and f not in self.places]
        return ([f.name for f in fields if f.width is None],
                [f.name for f in fields if f.width is not None])

    def find(self, name, path):
        """The Fields that a path of members names in the type name."""
        if name in self.typedefs:
            record, dims = self.typedefs[name]
            records = [record] if record is not None and dims == 0 else []
        else:
            records = self.tagged.get(name, [])
        fields = []
        for part in path.replace("[0]", "").split("."):
            fields = [f for r in records if r is not None for f in r.members() if f.name == part]
            records = [f.record for f in fields]
        return fields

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
        for name in self.constants:
            question = f'_Static_assert(({name}) == ({name}), "");'
            value, own = f"clang: value {name}", f"value {name}"
            require([value if value in messages else own], question, NO_CONSTANT)
            by_rule = [f"clang18: type {name}", f"clang23: type {name}"]
            require(by_rule if messages.intersection(by_rule) else [f"clang: type {name}"],
                    question, NO_CONSTANT)

        found = {}
        for m in messages:
            if m.startswith("offsetof "):
                name, path = m[len("offsetof "):].rsplit(" ", 1)
                fields = [f for f in self.find(name, path) if f.width is None]
                found.update((f, None) for f in fields)
                if not fields:
                    unknown.append(m)
            elif m not in known:
                unknown.append(m)
        for b in bit_fields:
            fields = [f for f in self.find(b.record, b.path) if f.width is not None]
            found.update((f, b) for f in fields)
            if not fields:
                unknown.append(b.message())
            elif all(f.width != b.width for f in fields):
                wrong.append(f"{b.message()}: subc gives it {b.width} bits, Clang's AST "
                             f"{fields[0].width}")
            elif b.missing_bits():
                wrong.append(f"{b.message()}: no object of its value "
                             + ", ".join(f"1 << {i}" for i in b.missing_bits()[:8]))
        for f, (name, path) in self.places.items():
            if f not in found:
                what = f"assertion offsetof {name} {path}" if f.width is None else \
                    f"objects of the bit-field {name} {path}"
                missing.append(Missing(
                    f"no {what}", f'_Static_assert(__builtin_offsetof({name}, {path}) >= 0, "");',
                    NO_MEMBER))
        return missing, wrong, sorted(unknown)
