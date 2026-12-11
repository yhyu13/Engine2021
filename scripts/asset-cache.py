#!/usr/bin/env python3
"""Content-addressed asset hash cache (AF-047).

Hashes files by FNV-1a and reuses a manifest entry when size and mtime match.
A corrupt manifest is treated as empty and rebuilt.
"""
import argparse
import json
import os
import sys
import tempfile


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


def load_manifest(path):
    try:
        with open(path) as f:
            data = json.load(f)
        if isinstance(data, dict) and isinstance(data.get("files"), dict):
            return data["files"]
    except Exception:
        pass
    return {}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("dir")
    ap.add_argument("--manifest", default=None)
    ap.add_argument("--verify", action="store_true", help="rehash every file")
    args = ap.parse_args()
    manifest_path = args.manifest or os.path.join(args.dir, ".assetcache.json")
    old = {} if args.verify else load_manifest(manifest_path)

    files = {}
    hits = misses = updated = 0
    for base, _, names in os.walk(args.dir):
        for name in names:
            if name == ".assetcache.json":
                continue
            p = os.path.join(base, name)
            rel = os.path.relpath(p, args.dir)
            try:
                st = os.stat(p)
            except OSError:
                continue
            entry = old.get(rel)
            if entry and entry.get("size") == st.st_size and entry.get("mtime_ns") == st.st_mtime_ns:
                files[rel] = entry
                hits += 1
                continue
            digest = fnv1a(p)
            if entry and entry.get("hash") == digest:
                hits += 1
            else:
                updated += 1
            files[rel] = {"size": st.st_size, "mtime_ns": st.st_mtime_ns, "hash": digest}
            misses += 1

    doc = {"schema_version": 2, "root": os.path.abspath(args.dir), "files": files}
    fd, tmp = tempfile.mkstemp(dir=os.path.dirname(manifest_path) or ".")
    with os.fdopen(fd, "w") as f:
        json.dump(doc, f, indent=2, sort_keys=True)
    os.replace(tmp, manifest_path)

    print(json.dumps({"files": len(files), "hits": hits, "misses": misses,
                      "updated": updated, "manifest": manifest_path}, indent=2))
    return 0


if __name__ == "__main__":
    sys.exit(main())
