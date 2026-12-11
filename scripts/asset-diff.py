#!/usr/bin/env python3
"""Compare two asset directories by relative path, size and FNV-1a hash (AF-044)."""
import argparse
import json
import os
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


def scan(root):
    out = {}
    for base, _, files in os.walk(root):
        for name in files:
            p = os.path.join(base, name)
            rel = os.path.relpath(p, root)
            try:
                out[rel] = (os.path.getsize(p), fnv1a(p))
            except OSError:
                continue
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("left")
    ap.add_argument("right")
    ap.add_argument("--fail-on-diff", action="store_true")
    args = ap.parse_args()
    a, b = scan(args.left), scan(args.right)
    added = sorted(set(b) - set(a))
    removed = sorted(set(a) - set(b))
    changed = []
    for rel in sorted(set(a) & set(b)):
        if a[rel] != b[rel]:
            changed.append({"path": rel, "left": a[rel], "right": b[rel]})
    report = {
        "identical": not (added or removed or changed),
        "added": added,
        "removed": removed,
        "changed": changed,
        "counts": {"left": len(a), "right": len(b)},
    }
    print(json.dumps(report, indent=2))
    if args.fail_on_diff and not report["identical"]:
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
