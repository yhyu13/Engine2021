#!/usr/bin/env python3
"""Binary and asset size report with optional budget gates (AF-083)."""
import argparse
import json
import os
import sys
from collections import Counter


def dir_stats(path):
    total = 0
    counts = Counter()
    largest = []
    for root, _, files in os.walk(path):
        for name in files:
            p = os.path.join(root, name)
            try:
                size = os.path.getsize(p)
            except OSError:
                continue
            total += size
            counts[os.path.splitext(name)[1].lower() or "<none>"] += size
            largest.append((size, p))
    largest.sort(reverse=True)
    return total, counts, largest[:10]


def mb(n):
    return n / (1024.0 * 1024.0)


def main():
    ap = argparse.ArgumentParser()
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    ap.add_argument("--binary", default=os.path.join(root, "samples/demo/bin/Debug/Demo"))
    ap.add_argument("--assets", default=os.path.join(root, "samples/demo/bin/Debug/asset"))
    ap.add_argument("--bin-budget-mb", type=float, default=800.0)
    ap.add_argument("--asset-budget-mb", type=float, default=600.0)
    ap.add_argument("--json", action="store_true")
    args = ap.parse_args()

    report = {"binary": {}, "assets": {}, "ok": True, "issues": []}

    if os.path.exists(args.binary):
        b = os.path.getsize(args.binary)
        report["binary"] = {"path": args.binary, "bytes": b, "mb": round(mb(b), 1),
                            "budget_mb": args.bin_budget_mb}
        if mb(b) > args.bin_budget_mb:
            report["ok"] = False
            report["issues"].append(f"binary {mb(b):.1f} MB exceeds {args.bin_budget_mb} MB")
    else:
        report["ok"] = False
        report["issues"].append("binary not found")

    if os.path.isdir(args.assets):
        total, counts, largest = dir_stats(args.assets)
        report["assets"] = {
            "path": args.assets, "bytes": total, "mb": round(mb(total), 1),
            "budget_mb": args.asset_budget_mb,
            "by_extension_mb": {k: round(mb(v), 1) for k, v in counts.most_common(10)},
            "largest": [{"path": p, "mb": round(mb(s), 1)} for s, p in largest],
        }
        if mb(total) > args.asset_budget_mb:
            report["ok"] = False
            report["issues"].append(f"assets {mb(total):.1f} MB exceeds {args.asset_budget_mb} MB")
    else:
        report["ok"] = False
        report["issues"].append("asset directory not found")

    if args.json:
        print(json.dumps(report, indent=2))
    else:
        b = report["binary"]
        a = report["assets"]
        print(f"binary : {b.get('mb', 0):8.1f} MB  (budget {args.bin_budget_mb:.0f})")
        print(f"assets : {a.get('mb', 0):8.1f} MB  (budget {args.asset_budget_mb:.0f})")
        if a.get("by_extension_mb"):
            print("assets by type:")
            for ext, size in a["by_extension_mb"].items():
                print(f"  {ext:8s} {size:8.1f} MB")
        print("SIZE: PASS" if report["ok"] else "SIZE: FAIL")
        for issue in report["issues"]:
            print("  " + issue)
    return 0 if report["ok"] else 1


if __name__ == "__main__":
    sys.exit(main())
