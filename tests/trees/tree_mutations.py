"""
tree_mutations.py - for tests/trees/test_compare_trees.py: changes the captured trees of Clang and
of subc in one place at a time, each field of each node in turn, and compares them with what they
were captured with. Every change must be found, and at the node changed, unless it is in one of the
tables here: those say what utils/compare-trees.py does not compare, and why.

The changes are made from the captured text, not from the tables of the script: a field that a
capture has and that the script does not compare fails here until it is in a table.
"""

import importlib.util
import json
import os
import re
import sys
import tempfile
from collections import namedtuple

HERE = os.path.dirname(os.path.abspath(__file__))
CAPTURED = os.path.join(HERE, "captured")
UTILS = os.path.join(HERE, "..", "..", "utils")
SCRIPT = os.path.join(UTILS, "compare-trees.py")


def load_script():
    """The module utils/compare-trees.py."""
    sys.path.insert(0, UTILS)
    spec = importlib.util.spec_from_file_location("compare_trees", SCRIPT)
    mod = importlib.util.module_from_spec(spec)
    sys.modules["compare_trees"] = mod
    spec.loader.exec_module(mod)
    return mod


compare_trees = load_script()

# ---------------------------------------------------------------------------------------------
# What is not compared

# The fields of any node of Clang's.
MARKS = {
    "isUsed": "how often a declaration is used", "isReferenced": "how often it is used",
    "mangledName": "the name follows from the declaration", "canOverflow": "follows from the type",
    "nonOdrUseReason": "a mark of C++", "isPartOfExplicitCast": "the cast is over it",
    "variadic": "it is in the type", "parentDeclContextId": "it is where the node is",
    "typeAliasDeclId": "subc's dump has no number for the name of a type",
    "storageDuration": "of a wrapper", "loc": "a place", "range": "a place",
}
# (kind, field): what is not compared of Clang's nodes of that kind.
FIELDS = {
    ("UnaryExprOrTypeTraitExpr", "argType.desugaredQualType"): "only the text is in subc's dump",
    ("CompoundAssignOperator", "computeLHSType.desugaredQualType"): "likewise",
    ("CompoundAssignOperator", "computeResultType.desugaredQualType"): "likewise",
    ("DeclRefExpr", "referencedDecl.type"): "its text is compared, the rest is the declaration's",
    ("InitListExpr", "field.id"): "the name tells it",
    ("InitListExpr", "field.type"): "that of the member is compared where it is declared",
    ("CleanupAttr", "cleanup_function.type"): "that of the function is, where it is declared",
    ("FieldDecl", "isImplicit"): "a member is anonymous if it has no name",
}
# The parts of Clang's trees that subc's dump does not have, by the kind of the node and of the one
# it is in: all in them but `value` of a ConstantExpr, which is that of the entity.
HIDDEN = {
    ("EnumConstantDecl", "ConstantExpr"): "the expression of an enumerator",
    ("EnumConstantDecl", "ImplicitCastExpr"): "likewise",
    ("FieldDecl", "ConstantExpr"): "the expression of the width of a bit-field",
    ("AlignedAttr", "ConstantExpr"): "the expression of an alignment",
    ("StaticAssertDecl", "StringLiteral"): "the message",
}
# What subc's dump has of it alone: whether the value of the condition is 0.
CHOICE = ("ChooseExpr", "ConstantExpr")
WRAPPERS = ("ConstantExpr", "ExprWithCleanups", "MaterializeTemporaryExpr")
# The keys of subc's nodes that Clang's output does not have.
NOT_IN_CLANG = {
    ("CaseStmt", "constant"), ("CharacterLiteral", "prefix"), ("OffsetOfExpr", "of"),
    ("TypeTraitExpr", "types"), ("Association", "desugared"),
}

Survivor = namedtuple("Survivor", "what where")


# What the capture `rules` has that a rule changes: (the versions of Clang, the side, the name of
# the rule, patterns for the path with the declaration before it, and for the change).
SIZE = r"type\.desugaredQualType: unsigned long -> None"
BY_RULE = [
    ((23,), "clang", "size-names: the text says what the desugared one does", r".*", SIZE),
    ((23,), "clang", "typedef-tag: without it this is what Clang 18 has", r"typedef_tag: .*",
     r"type\.desugaredQualType: struct Tagged -> None"),
    ((23,), "clang", "label-attribute: subc's dump has none", r"label_attribute: .*/LabelStmt",
     r"without its UnusedAttr|UnusedAttr twice"),
    ((18, 23), "clang", "enumerator-tag: it is moved out", r"Enumerator_tag: EnumDecl",
     r"RecordDecl after the next"),
    ((18, 23), "subc", "atomic-call, atomic-flag: Clang has the name of the function alone",
     r"atomic_(?:call|flag): .*CallExpr/ImplicitCastExpr(?:/DeclRefExpr)?",
     r"(?:without )?(?:type|decltype|category|decl)\b.*"),
    ((18, 23), "subc", "elided-update: Clang does not have the whole",
     r"elided_update: .*/DesignatedInitUpdateExpr/ImplicitCastExpr(?:/DeclRefExpr)?",
     r"(?!a key).*"),
]


# ---------------------------------------------------------------------------------------------
# A comparison in this process


def compare(clang_lines, trees, major, reader_of_subc=compare_trees.SubcDump):
    """The Result of comparing the lines of Clang's output (bytes) with subc's text, or the
    TreeError it ends in."""
    result = compare_trees.Result()
    setup = compare_trees.Setup(None, None, "x86_64-linux-gnu", major, None, [], None, None,
                                None, True, True, None)
    reader = compare_trees.DeclarationReader("@TEXT@", compare_trees.TreeLimits())
    comparison = compare_trees.Comparison(major, result, True)
    with tempfile.NamedTemporaryFile(suffix=".trees") as f:
        f.write(trees.encode())
        f.flush()
        try:
            with reader_of_subc(f.name) as dump:
                compare_trees.compare_declarations(setup, comparison,
                                                   reader.declarations(clang_lines), dump)
        except compare_trees.TreeError as e:
            return e
    return result


def title_of(node, kind=None):
    """What a report calls a declaration."""
    return node.get("name") or \
        f"unnamed {node.get('tagUsed', node.get('tag', kind or node['kind']))}"


def read_captured(name, major):
    """(Clang's output as JSON, subc's lines) of a capture."""
    with open(os.path.join(CAPTURED, f"{name}.clang-{major}.json"), encoding="utf-8") as f:
        tree = json.load(f)
    with open(os.path.join(CAPTURED, f"{name}.trees"), encoding="utf-8") as f:
        lines = f.read().splitlines()
    return tree, lines


def to_lines(tree):
    """The lines of Clang's output for the JSON."""
    return json.dumps(tree, indent=2, ensure_ascii=False).encode().split(b"\n")


# ---------------------------------------------------------------------------------------------
# The changes of Clang's side

IDS = ("id", "previousDecl", "declId", "targetLabelDeclId", "referencedMemberDecl")


class Site:
    """A node of Clang's, and where it is."""

    def __init__(self, node, parents):
        self.node = node
        self.parents = parents  # [the declaration of the file scope, ..., the parent]

    def declaration(self):
        """The declaration of the file scope it is in."""
        return (self.parents + [self.node])[0]

    def path(self):
        """The kinds from the declaration down to it, as in a report."""
        nodes = self.parents[1:] + [self.node]
        if self.node.get("kind", "").endswith("Attr"):
            nodes.pop()  # it is reported at what it is on
        kinds = [n.get("kind", "Association") for n in nodes or [self.parents[0]]]
        return "/".join(k for k in kinds if k not in WRAPPERS)


def sites(tree):
    """The Sites of the nodes that are compared."""
    res = []
    todo = [(j, []) for j in reversed(tree["inner"]) if not j.get("isImplicit")]
    while todo:
        node, parents = todo.pop()
        if not node or node.get("implicit") or node.get("inherited") or \
                node.get("kind", "").endswith(("Type", "IndirectFieldDecl")):
            continue
        res.append(Site(node, parents))
        if parents and (parents[-1].get("kind"), node.get("kind")) in HIDDEN or \
                node.get("kind") == "OpaqueValueExpr":
            continue
        inside = node.get("array_filler", []) + node.get("inner", [])
        todo += [(k, parents + [node]) for k in reversed(inside)]
    return res


def other_id(tree, value):
    """The id of another entity of the kind of that with the id value, or None."""
    kinds, first = {}, {}
    todo = [j for j in reversed(tree["inner"]) if not j.get("isImplicit")]
    while todo:
        j = todo.pop()
        if j:
            if j.get("kind", "").endswith("Decl"):
                kinds[j["id"]] = j["kind"]
                before = j.get("previousDecl")
                first[j["id"]] = first.get(before, before) or j["id"]
            elif j.get("kind") == "LabelStmt":
                kinds[j["declId"]] = "label"
            todo += reversed(j.get("array_filler", []) + j.get("inner", []))
    return next((i for i, k in sorted(kinds.items()) if k == kinds.get(value)
                 and first.get(i, i) != first.get(value, value)), None)


def changed_values(tree, field, value):
    """[another value for a field of Clang's], None for its removal."""
    if field in IDS or field == "typeAliasDeclId":
        new = other_id(tree, value)
        return [new] if new else []
    if value is True:
        return [None]
    if value is False:
        return [True]
    if isinstance(value, int):
        return [value + 1]
    if not isinstance(value, str):
        return []
    if value.lstrip("-").isdigit():
        return [str(int(value) + 1), None]
    if value.endswith('"'):
        return [value[:-1] + 'Z"', None]
    try:
        return [str(float(value) + 1), None]
    except ValueError:
        return [value + "X", None]


def clang_changes(tree, lines):
    """Yield (what is changed, the Site, whether it need not be found, a function that makes the
    change and returns one that takes it back) for each change of a field."""
    def setter(holder, field, new):
        def change():
            old = dict(holder)
            if new is None:
                del holder[field]
            else:
                holder[field] = new

            def back():
                holder.clear()
                holder.update(old)
            return back
        return change

    for site in sites(tree):
        node, kind = site.node, site.node.get("kind")
        parent = site.parents[-1] if site.parents else {}
        hidden = (parent.get("kind"), kind) in HIDDEN
        for field, value in list(node.items()):
            if field in ("inner", "array_filler", "loc", "range"):
                continue
            uncompared = field in MARKS or \
                hidden and (field != "value" or kind == "StringLiteral") or \
                (parent.get("kind"), kind) == CHOICE and value == "1" or \
                kind in WRAPPERS and field != "value" or \
                field == "id" and not kind.endswith("Decl")
            holders = [(field, node, field, value)]
            if isinstance(value, dict):
                holders = [(f"{field}.{f}", value, f, v) for f, v in list(value.items())]
                if "qualType" in value and "desugaredQualType" not in value:
                    holders.append((f"{field}.desugaredQualType", value, "desugaredQualType",
                                    value["qualType"]))
            for what, holder, f, v in holders:
                for new in changed_values(tree, f, v):
                    if f == "desugaredQualType" and f not in holder and new is None:
                        continue
                    # Without its sugar an unnamed tag has another spelling.
                    free = uncompared or f in MARKS or \
                        any((kind, what[:i]) in FIELDS for i in range(len(what) + 1)) or \
                        f == "desugaredQualType" and new is None and "(unnamed at" in v
                    yield f"{what}: {v} -> {new}", site, free, setter(holder, f, new)
        if not hidden and kind not in WRAPPERS:
            yield "a field that nobody knows", site, False, setter(node, "surprise", 1)


def without_ids(node):
    """The text of a node but for its ids."""
    return re.sub(r'"0x[0-9a-f]+"', "", json.dumps(node))


def not_compared(node):
    """Whether a node is one that has no line in subc's dump, or needs none twice."""
    return bool(node) and (node.get("implicit", False) or node.get("kind", "").endswith(
        ("Type", "IndirectFieldDecl", "C11NoReturnAttr")))


def clang_moves(tree):
    """Yield the same for each child taken away, there twice, or exchanged with the next one."""
    def setter(children, new):
        def change():
            old = list(children)
            children[:] = new

            def back():
                children[:] = old
            return back
        return change

    for site in sites(tree):
        kind = site.node.get("kind", "Association")
        children = site.node.get("inner")
        if not children or kind in WRAPPERS or kind.endswith("Attr") or kind == "TypedefDecl" or \
                kind in ("EnumConstantDecl", "FieldDecl", "OpaqueValueExpr"):
            continue
        for i, child in enumerate(children):
            if not_compared(child):
                continue
            free = kind == "StaticAssertDecl" and i == 1  # the message
            name = child.get("kind", "an association") if child else "null"
            yield f"without its {name}", site, free, setter(children,
                                                            children[:i] + children[i + 1:])
            yield f"{name} twice", site, free, setter(children, children[:i + 1] + children[i:])
            after = children[i + 1] if i + 1 < len(children) else child
            free = not_compared(after) or \
                any(c and c.get("kind", "").endswith("Attr") for c in (child, after))
            if without_ids(after) != without_ids(child):
                yield (f"{name} after the next", site, free,
                       setter(children, children[:i] + [after, child] + children[i + 2:]))


# ---------------------------------------------------------------------------------------------
# The changes of subc's side


def subc_nodes(lines):
    """[(the index of the line, its depth, its parts, the path as in a report, the name of the
    declaration)]."""
    res, path, name = [], [], None
    for i, line in enumerate(lines[1:-1], 1):
        depth, *parts = line.split("\t")
        del path[int(depth):]
        path.append(parts[0])
        if depth == "0":
            name = title_of(dict(p.partition("=")[::2] for p in parts[1:] if "=" in p),
                            parts[0])
        res.append((i, int(depth), parts, "/".join(path[1:]) or parts[0], name))
    return res


def subc_changes(tree, lines):
    """Yield (what is changed, (the path, the declaration), whether it need not be found, the
    changed lines) for each change of a key."""
    nodes = subc_nodes(lines)
    numbers = {}
    for _, _, parts, _, _ in nodes:
        if parts[0].endswith("Decl"):
            for p in parts:
                if p.startswith("decl="):
                    numbers.setdefault(parts[0], []).append(p[5:])
    for i, depth, parts, path, name in nodes:
        def with_parts(new, i=i, depth=depth):
            return lines[:i] + ["\t".join([str(depth)] + new)] + lines[i + 1:]

        kind = parts[0]
        for p, part in enumerate(parts[1:], 1):
            key, _, value = part.partition("=")
            free = (kind, key) in NOT_IN_CLANG
            unsugared = free or key == "desugared" and "(unnamed at" in value
            if key == "decl":
                of = next((x[9:] for x in parts if x.startswith("declkind=")), kind)
                new = next((n for n in numbers.get(of, []) if n != value), None)
                if new is None:  # another number of a declaration means nothing
                    new, free = "99999", True
            elif value.lstrip("-").isdigit():
                new = str(int(value) + 1)
            else:
                new = value + "X"
            yield (f"{key}: {value} -> {new}", (path, name), free,
                   with_parts(parts[:p] + [f"{key}={new}"] + parts[p + 1:]))
            yield f"without {key}", (path, name), unsugared, with_parts(parts[:p] + parts[p + 1:])
        yield "a key that nobody knows", (path, name), False, with_parts(parts + ["surprise=1"])


def subc_moves(tree, lines):
    """Yield the same for each node taken away, there twice, or exchanged with the next one."""
    nodes = subc_nodes(lines)
    m = lines[-1].split("nodes=")
    declarations = int(lines[-1].split("declarations=")[1].split("\t")[0])

    def finished(body, roots=0):
        end = f"{m[0]}nodes={len(body)}".replace(f"declarations={declarations}",
                                                 f"declarations={declarations + roots}")
        return lines[:1] + body + [end]

    for n, (i, depth, parts, path, name) in enumerate(nodes):
        def end_of(n):
            """The index in nodes after the last one in the node n."""
            e = n + 1
            while e < len(nodes) and nodes[e][1] > nodes[n][1]:
                e += 1
            return e

        body = lines[1:-1]
        end = end_of(n)
        where = (path.rpartition("/")[0] or "Decl", name)
        yield (f"without its {parts[0]}", where, False,
               finished(body[:n] + body[end:], -(depth == 0)))
        yield (f"{parts[0]} twice", where, False,
               finished(body[:end] + body[n:end] + body[end:], depth == 0))
        if end < len(nodes) and nodes[end][1] == depth and depth > 0:
            after = end_of(end)
            if body[n:end] != body[end:after]:
                yield (f"{parts[0]} after the next", where, "Attr" in (parts[0], nodes[end][2][0]),
                       finished(body[:n] + body[end:after] + body[n:end] + body[after:]))


# ---------------------------------------------------------------------------------------------
# All of them


def found(result, path, name, what):
    """Whether a comparison ended in an error, or found the change what at the node of the path in
    the declaration name; the one it is in will do for a node of another kind, one below it for
    children that moved, and any place for another number of a declaration."""
    if not isinstance(result, compare_trees.Result):
        return True
    if re.match(r"(?:without )?(?:id|decl|previousDecl|declId|label|cleanup_function.id)\b", what):
        return bool(result.differences)
    if what.endswith((" twice", " after the next")) or what.startswith("without its"):
        root = path.endswith("Decl") and "/" not in path
        return any(d.declaration == name and (root or (d.path + "/").startswith(path + "/"))
                   for d in result.differences)
    return any((name is None or d.declaration == name) and
               (d.path in (path, path.rpartition("/")[0]) or "/" not in path + d.path)
               for d in result.differences)


def run_changes(task):
    """(how many changes were made, the Survivors: those that were not found, or not at their node)
    of a part of the changes of a capture: task is (name, major, `clang` or `subc`, `fields` or
    `moves`, which part, of how many, the differences there are without a change)."""
    name, major, side, what, part, of, known = task
    tree, lines = read_captured(name, major)
    clang_text, text = to_lines(tree), "\n".join(lines) + "\n"
    make = {("clang", "fields"): clang_changes, ("clang", "moves"): lambda t, _: clang_moves(t),
            ("subc", "fields"): subc_changes, ("subc", "moves"): subc_moves}[side, what]
    count, survivors = 0, []
    for i, (shown, where, free, change) in enumerate(make(tree, lines)):
        if i % of != part or free:
            continue
        count += 1
        if side == "clang":
            declaration = title_of(where.declaration())
            path = where.path()
            back = change()
            result = compare(to_lines(tree), text, major)
            back()
        else:
            path, declaration = where
            result = compare(clang_text, "\n".join(change) + "\n", major)
        if isinstance(result, compare_trees.Result):
            result.differences = [d for d in result.differences if tuple(d) not in known]
        where_is = f"{declaration}: {path}"
        by_rule = any(major in versions and side == s and re.fullmatch(place, where_is) and
                      re.fullmatch(changed, shown)
                      for versions, s, _, place, changed in BY_RULE)
        if name != "everything":
            # The rules take nodes off the path.
            ok = by_rule or not isinstance(result, compare_trees.Result) or \
                bool(result.differences)
        else:
            ok = by_rule or found(result, path, declaration, shown)
        if not ok:
            others = "" if not isinstance(result, compare_trees.Result) or \
                not result.differences else f" (found at {result.differences[0]})"
            survivors.append(Survivor(f"{side}: {shown}{others}", where_is))
    return count, survivors
