#!/usr/bin/env python3
"""Content-GUID asset database with dependency edges (AF-036).

GUIDs are content hashes, so renaming a file keeps its GUID. Dependencies are
parsed from OBJ (mtllib) and MTL (map_*) references and resolved to GUIDs.
"""
import argparse
import json
import os
import re
import sys


def fnv1a(path):
    h = 1469598103934665603
    with open(path, "rb") as f:
        while True:
            buf = f.read(1 << 16)
            if not buf:
                break
            for b in buf:
                h ^= b
                h = (h * 1099511628211) & 0xFFFFFFFFFFFFFFFF
    return f"0x{h:016x}"


def parse_refs(path):
    refs = []
    ext = os.path.splitext(path)[1].lower()
    try:
        with open(path, errors="replace") as f:
            for line in f:
                line = line.strip()
                if ext == ".obj" and line.lower().startswith("mtllib "):
                    refs.append(line.split(None, 1)[1].strip())
                elif ext == ".mtl":
                    m = re.match(r"^map_\w+\s+(.+)$", line, re.I)
                    if m:
                        refs.append(m.group(1).strip())
    except OSError:
        pass
    return refs


def build(root, manifest_path):
    assets = {}
    for base, _, files in os.walk(root):
        for name in files:
            p = os.path.join(base, name)
            if os.path.abspath(p) == os.path.abspath(manifest_path):
                continue
            rel = os.path.relpath(p, root)
            guid = fnv1a(p)
            deps = []
            for ref in parse_refs(p):
                ref_path = os.path.normpath(os.path.join(os.path.dirname(p), ref))
                deps.append(os.path.relpath(ref_path, root))
            assets[rel] = {"guid": guid, "size": os.path.getsize(p), "deps": deps}

    guid_by_path = {rel: a["guid"] for rel, a in assets.items()}
    unresolved = []
    entries = []
    for rel in sorted(assets):
        a = assets[rel]
        dep_guids = []
        for dep in a["deps"]:
            if dep in guid_by_path:
                dep_guids.append(guid_by_path[dep])
            else:
                unresolved.append({"asset": rel, "missing_dependency": dep})
        entries.append({"path": rel, "guid": a["guid"], "size": a["size"], "deps": dep_guids})

    doc = {"schema_version": 1, "root": os.path.abspath(root),
           "assets": entries, "unresolved": unresolved}
    with open(manifest_path, "w") as f:
        json.dump(doc, f, indent=2)
    return doc


def load(manifest_path):
    with open(manifest_path) as f:
        return json.load(f)


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    b = sub.add_parser("build")
    b.add_argument("dir")
    b.add_argument("--manifest", default=None)
    l = sub.add_parser("list")
    l.add_argument("--manifest", default=None)
    f = sub.add_parser("find")
    f.add_argument("guid")
    f.add_argument("--manifest", default=None)
    args = ap.parse_args()

    manifest = args.manifest
    if manifest is None:
        root = getattr(args, "dir", os.getcwd())
        manifest = os.path.join(root, ".assetdb.json") if args.cmd == "build" else ".assetdb.json"

    if args.cmd == "build":
        doc = build(args.dir, manifest)
        print(json.dumps({"assets": len(doc["assets"]), "unresolved": len(doc["unresolved"]),
                          "manifest": manifest}, indent=2))
        return 0
    if not os.path.exists(manifest):
        print(f"FAIL: manifest not found: {manifest}")
        return 1
    doc = load(manifest)
    if args.cmd == "list":
        for a in doc["assets"]:
            print(f"{a['guid']}  {a['path']}  ({a['size']} bytes, {len(a['deps'])} deps)")
        return 0
    for a in doc["assets"]:
        if a["guid"] == args.guid:
            print(json.dumps(a))
            return 0
    print("not found")
    return 1


if __name__ == "__main__":
    sys.exit(main())
