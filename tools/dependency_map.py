#!/usr/bin/env python3
"""Dependency map of imagingsuite's targets (roadmap #P0).

Reads the link graph that CMake writes with ``cmake --graphviz=<file>`` and scans the sources for ``#include``
lines, assigns every target to a layer by its folder and lists the dependencies that point upwards.

Layers, lowest first: core/kipl, core/algorithms, core/modules, GUI, frameworks, applications, Python modules
(package/bindings). A dependency of a target on a target in a higher layer is "upwards"; packages must not have those
(a lower package cannot depend on a higher one).

usage: dependency_map.py <deps.dot> <imagingsuite source folder> [--markdown out.md]
"""
import argparse
import collections
import os
import re
import sys

LAYERS = [  # (rank, name, folder prefix)
    (0, "core/kipl", "core/kipl/"),
    (1, "core/algorithms", "core/algorithms/"),
    (2, "core/modules", "core/modules/"),
    (3, "GUI", "GUI/"),
    (4, "frameworks", "frameworks/"),
    (5, "applications", "applications/"),
    (6, "Python modules", "package/bindings/"),
]
SOURCE_EXT = (".h", ".hpp", ".hxx", ".cpp", ".cxx", ".cc", ".c", ".mm")
DECL = re.compile(r"^\s*(?:add_library|add_executable|qt_add_executable|qt6_add_executable|pybind11_add_module)"
                  r"\s*\(\s*([A-Za-z0-9_${}]+)", re.M)
SET_NAME = re.compile(r"^\s*set\s*\(\s*TARGET_NAME\s+\"?([A-Za-z0-9_]+)\"?", re.M)
INCLUDE = re.compile(r'^\s*#\s*include\s*[<"]([^>"]+)[>"]', re.M)
INC_DIRS = re.compile(r"(?:target_include_directories|include_directories)\s*\(([^)]*)\)", re.S)


def layer_of(path):
    for rank, name, prefix in LAYERS:
        if path.startswith(prefix):
            return rank, name
    return None, None


def find_include_paths(src, folders):
    """(target, other target) -> include folders a CMakeLists.txt adds that belong to the other target."""
    edges = collections.defaultdict(list)
    by_folder = collections.defaultdict(list)
    for t, f in folders.items():
        by_folder[f].append(t)
    for folder, ts in by_folder.items():
        cm = os.path.join(src, folder, "CMakeLists.txt")
        text = "\n".join(line.split("#", 1)[0] for line in open(cm, encoding="utf-8", errors="replace").read().splitlines())
        for block in INC_DIRS.findall(text):
            for tok in block.split():
                tok = tok.strip('"')
                tok = tok.replace("${CMAKE_CURRENT_SOURCE_DIR}/", "").replace("${CMAKE_CURRENT_LIST_DIR}/", "")
                if "$" in tok or tok.isupper() or not tok or tok.startswith("/"):
                    continue
                path = os.path.normpath(os.path.join(folder, tok)).replace(os.sep, "/") + "/"
                if not os.path.isdir(os.path.join(src, path)):
                    continue
                o = owner(path, folders) or owner(path.rstrip("/").rsplit("/", 1)[0] + "/", folders)
                for t in ts:
                    if o is not None and o != t and folders[o] != folders[t]:
                        if tok not in edges[(t, o)]:
                            edges[(t, o)].append(tok)
    return edges


def find_targets(src):
    """target name -> folder (relative to src) of the CMakeLists.txt that declares it."""
    targets = {}
    for top in ("core", "GUI", "frameworks", "applications"):
        for root, _, files in os.walk(os.path.join(src, top)):
            if "CMakeLists.txt" not in files:
                continue
            text = open(os.path.join(root, "CMakeLists.txt"), encoding="utf-8", errors="replace").read()
            text = "\n".join(line.split("#", 1)[0] for line in text.splitlines())  # drop comments
            names = SET_NAME.findall(text)
            for decl in DECL.findall(text):
                name = names[0] if decl == "${TARGET_NAME}" and names else decl
                if "$" not in name:
                    targets[name] = os.path.relpath(root, src).replace(os.sep, "/") + "/"
    return targets


def read_dot(path):
    """Edges between targets of the CMake graphviz file: list of (from, to)."""
    text = open(path, encoding="utf-8").read()
    labels = dict(re.findall(r'"(node\d+)"\s*\[\s*label\s*=\s*"([^"]+)"', text))
    edges = set()
    for a, b in re.findall(r'"(node\d+)"\s*->\s*"(node\d+)"', text):
        if a in labels and b in labels:
            edges.add((labels[a], labels[b]))
    return edges


def owner(path, folders):
    """The target whose folder is the longest prefix of path."""
    best = None
    for name, folder in folders.items():
        if path.startswith(folder) and (best is None or len(folder) > len(folders[best])):
            best = name
    return best


def scan_includes(src, folders):
    """(from target, to target) -> list of (file, include) for includes of headers that belong to another target."""
    headers = collections.defaultdict(set)  # basename and trailing paths -> owning targets
    files = []
    for top in ("core", "GUI", "frameworks", "applications"):
        for root, _, names in os.walk(os.path.join(src, top)):
            for n in names:
                if n.endswith(SOURCE_EXT):
                    rel = os.path.relpath(os.path.join(root, n), src).replace(os.sep, "/")
                    t = owner(rel, folders)
                    if t is None:
                        continue
                    files.append((rel, t))
                    if n.endswith((".h", ".hpp", ".hxx")):
                        parts = rel.split("/")
                        for k in range(1, 4):  # "x.h", "dir/x.h", "a/dir/x.h"
                            headers["/".join(parts[-k:])].add(t)
    edges = collections.defaultdict(list)
    for rel, t in files:
        text = open(os.path.join(src, rel), encoding="utf-8", errors="replace").read()
        for inc in INCLUDE.findall(text):
            if inc.startswith("."):  # relative to the including file
                path = os.path.normpath(os.path.join(os.path.dirname(rel), inc)).replace(os.sep, "/")
                if not os.path.isfile(os.path.join(src, path)):
                    continue
                o = owner(path, folders)
                if o is not None and o != t:
                    edges[(t, o)].append((rel, inc))
                continue
            key = inc
            owners = headers.get(key)
            if not owners and "/" in key:
                owners = headers.get(key.split("/")[-1]) if len(headers.get(key.split("/")[-1], ())) == 1 else None
            if not owners or t in owners:
                continue
            if len(owners) > 1:  # same header name in several targets: take one in the lowest layer, mark it
                target = sorted(owners, key=lambda o: (layer_of(folders[o])[0], o))[0]
                edges[(t, target)].append((rel, inc + " (ambiguous: " + ", ".join(sorted(owners)) + ")"))
            else:
                edges[(t, next(iter(owners)))].append((rel, inc))
    return edges


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("dot")
    ap.add_argument("src")
    ap.add_argument("--markdown")
    a = ap.parse_args()

    folders = find_targets(a.src)
    link = {(x, y) for x, y in read_dot(a.dot) if x in folders and y in folders and x != y}
    inc = scan_includes(a.src, folders)
    incdirs = find_include_paths(a.src, folders)
    built = {x for e in link for x in e} | {x for x, _ in read_dot(a.dot) if x in folders}

    def rank(t):
        return layer_of(folders[t])[0]

    def lname(t):
        return layer_of(folders[t])[1]

    out = []
    w = out.append
    w("# imagingsuite dependency map\n")
    w("Generated by `tools/dependency_map.py` from CMake's link graph (`cmake --graphviz`) and the `#include` lines of "
      "the sources. Layers, lowest first: " + ", ".join(f"`{n}`" for _, n, _ in LAYERS) + ".\n")
    w("## Targets per layer\n")
    w("| layer | targets (built in this configuration) | declared, not in the link graph |")
    w("|---|---|---|")
    for r, n, _ in LAYERS:
        ts = sorted(t for t in folders if rank(t) == r)
        w(f"| {n} | " + ", ".join(f"`{t}`" for t in ts if t in built) + " | "
          + ", ".join(f"`{t}`" for t in ts if t not in built) + " |")
    w("")
    w("## Link dependencies between layers\n")
    w("| from \\ to | " + " | ".join(n for _, n, _ in LAYERS) + " |")
    w("|---" * (len(LAYERS) + 1) + "|")
    for r, n, _ in LAYERS:
        cells = []
        for r2, _, _ in LAYERS:
            c = sum(1 for x, y in link if rank(x) == r and rank(y) == r2 and x != y)
            mark = " ⚠" if c and r2 > r else ""
            cells.append(f"{c}{mark}" if c else "")
        w(f"| {n} | " + " | ".join(cells) + " |")
    w("\nCounts of direct target links (`target_link_libraries`); ⚠ = upwards.\n")

    def section(title, edges, detail):
        w(f"## {title}\n")
        if not edges:
            w("None.\n")
            return
        w("| from | layer | to | layer | " + detail[0] + " |")
        w("|---|---|---|---|---|")
        for x, y in sorted(edges, key=lambda e: (rank(e[0]), e[0], e[1])):
            w(f"| `{x}` | {lname(x)} | `{y}` | {lname(y)} | {detail[1](x, y)} |")
        w("")

    up_link = {(x, y) for x, y in link if rank(y) > rank(x)}
    up_inc = {e for e in inc if rank(e[1]) > rank(e[0])}
    hidden = {e for e in inc if e not in link and e[0] in built and e[1] in built and rank(e[1]) <= rank(e[0])}
    section("Upward link dependencies", up_link, ("", lambda x, y: ""))
    section("Upward include dependencies", up_inc,
            ("files (first 3)", lambda x, y: "<br>".join(f"`{f}`: `{i}`" for f, i in inc[(x, y)][:3])
             + (f"<br>… {len(inc[(x, y)])} in all" if len(inc[(x, y)]) > 3 else "")))
    up_dirs = {e for e in incdirs if rank(e[1]) > rank(e[0])}
    section("Upward include paths (`include_directories` of another target's folder)", up_dirs,
            ("paths; headers included from there", lambda x, y: "<br>".join(f"`{d}`" for d in incdirs[(x, y)])
             + ("<br>used: " + ", ".join(sorted({f"`{i}`" for _, i in inc[(x, y)]})[:4]) if inc.get((x, y))
                else "<br>no header of it included")))
    section("Include dependencies without a direct link (same or lower layer)", hidden,
            ("files (first 2)", lambda x, y: "<br>".join(f"`{f}`: `{i}`" for f, i in inc[(x, y)][:2])
             + (f"<br>… {len(inc[(x, y)])} in all" if len(inc[(x, y)]) > 2 else "")))
    w("## All link dependencies between targets\n")
    for x in sorted({e[0] for e in link}, key=lambda t: (rank(t), t)):
        w(f"- `{x}` ({lname(x)}) → " + ", ".join(f"`{y}`" for y in sorted((y for z, y in link if z == x),
                                                                       key=lambda t: (-rank(t), t))))
    w("")
    text = "\n".join(out)
    if a.markdown:
        open(a.markdown, "w", encoding="utf-8").write(text)
    else:
        sys.stdout.write(text)


if __name__ == "__main__":
    main()
