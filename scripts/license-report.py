#!/usr/bin/env python3
"""Dependency license report (AF-081).

Scans known vendored dependencies for license files and flags missing ones.
Exit 0 unless --strict is passed and a license is missing.
"""
import argparse
import json
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

DEPS = [
    ("glad", "engine/external/glad"),
    ("GLFW", "engine/external/glfw"),
    ("SOIL2", "engine/external/SOIL2"),
    ("Dear ImGui", "engine/external/imgui/imgui"),
    ("Lua 5.4", "engine/external/lua540"),
    ("jsoncpp", "engine/external/jsoncpp"),
    ("tileson", "engine/external/tileson"),
    ("Remotery", "engine/external/Remotery"),
    ("GLM", "engine/vendors/glm"),
    ("spdlog", "engine/vendors/spdlog"),
    ("parallel-hashmap", "engine/vendors/phmap"),
    ("sol2", "engine/vendors/sol2"),
    ("Fast-BVH", "engine/vendors/Fast-BVH"),
    ("miniz-cpp", "engine/vendors/miniz-cpp"),
    ("Assimp", "engine/vendors/assimp"),
    ("FMOD", "engine/vendors/fmod"),
    ("minizip", "engine/vendors/assimp-linux/usr"),
]


def find_license(root):
    if not os.path.isdir(root):
        return None
    for base, dirs, files in os.walk(root):
        depth = base[len(root):].count(os.sep)
        if depth > 3:
            dirs[:] = []
            continue
        for name in files:
            low = name.lower()
            if low.startswith("license") or low.startswith("copying"):
                return os.path.relpath(os.path.join(base, name), ROOT)
    return None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--json", action="store_true")
    ap.add_argument("--strict", action="store_true")
    args = ap.parse_args()

    rows = []
    missing = 0
    for name, rel in DEPS:
        path = os.path.join(ROOT, rel)
        lic = find_license(path)
        if lic is None:
            missing += 1
        rows.append({"name": name, "path": rel, "license_file": lic,
                     "status": "found" if lic else "missing"})

    if args.json:
        print(json.dumps({"dependencies": rows, "missing": missing}, indent=2))
    else:
        print("| Dependency | License file | Status |")
        print("|---|---|---|")
        for r in rows:
            print(f"| {r['name']} | {r['license_file'] or '-'} | {r['status']} |")
        print(f"\nmissing license files: {missing}")
    if args.strict and missing:
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
