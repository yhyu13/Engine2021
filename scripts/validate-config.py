#!/usr/bin/env python3
"""Validate engine-config.json against the expected schema (AF-080)."""
import argparse
import json
import sys

SCHEMA = {
    "Title": str,
    "Width": int,
    "Height": int,
    "V-sync": bool,
    "GPU-sync": bool,
    "API": int,
    "Full-screen": int,
}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("path")
    args = ap.parse_args()
    try:
        import re
        text = open(args.path).read()
        # engine-config.json allows // and /* */ comments and trailing commas
        text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
        text = re.sub(r"//[^\n]*", "", text)
        text = re.sub(r",(\s*[}\]])", r"\1", text)
        doc = json.loads(text)
        cfg = doc.get("window", doc)
    except Exception as e:
        print(f"FAIL: cannot parse {args.path}: {e}")
        return 1
    errors = []
    for key, typ in SCHEMA.items():
        if key not in cfg:
            errors.append(f"missing {key}")
            continue
        if not isinstance(cfg[key], typ) or isinstance(cfg[key], bool) and typ is int:
            errors.append(f"{key} must be {typ.__name__}")
    if isinstance(cfg.get("Width"), int) and cfg["Width"] <= 0:
        errors.append("Width must be positive")
    if isinstance(cfg.get("Height"), int) and cfg["Height"] <= 0:
        errors.append("Height must be positive")
    if isinstance(cfg.get("API"), int) and cfg["API"] not in (0, 1):
        errors.append("API must be 0 (OpenGL) or 1 (Vulkan)")
    if errors:
        for e in errors:
            print(f"FAIL: {e}")
        return 1
    print(f"PASS: {args.path} matches the config schema")
    return 0


if __name__ == "__main__":
    sys.exit(main())
