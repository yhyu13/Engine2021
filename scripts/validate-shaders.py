#!/usr/bin/env python3
"""Static shader include validation (AF-042): missing files and cycles."""
import argparse
import json
import os
import re
import sys

INCLUDE = re.compile(r'^\s*#include\s+[<"](.+?)[>"]', re.M)
SHADER_EXT = {".vert", ".frag", ".geom", ".comp", ".tesc", ".tese", ".glsl", ".h"}


def validate(root):
    issues = []
    graph = {}

    def resolve(base, rel):
        return os.path.normpath(os.path.join(os.path.dirname(base), rel.strip()))

    def visit(path, stack):
        if path in stack:
            cycle = stack[stack.index(path):] + [path]
            issues.append({"type": "cycle", "files": cycle})
            return
        if path not in graph:
            deps = []
            try:
                text = open(path, errors="replace").read()
            except OSError:
                issues.append({"type": "missing", "file": path, "from": stack[-1] if stack else None})
                graph[path] = []
                return
            for rel in INCLUDE.findall(text):
                dep = resolve(path, rel)
                if not os.path.exists(dep):
                    issues.append({"type": "missing", "include": rel, "resolved": dep, "from": path})
                deps.append(dep)
            graph[path] = deps
        for dep in graph[path]:
            if os.path.exists(dep):
                visit(dep, stack + [path])

    for base, _, files in os.walk(root):
        for name in files:
            if os.path.splitext(name)[1].lower() in SHADER_EXT:
                visit(os.path.join(base, name), [])
    return issues


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("dir")
    ap.add_argument("--json", action="store_true")
    args = ap.parse_args()
    issues = validate(args.dir)
    if args.json:
        print(json.dumps({"ok": not issues, "issues": issues}, indent=2))
    else:
        for issue in issues:
            print(f"FAIL: {issue}")
        print("SHADERS: PASS" if not issues else f"SHADERS: FAIL ({len(issues)} issues)")
    return 0 if not issues else 1


if __name__ == "__main__":
    sys.exit(main())
