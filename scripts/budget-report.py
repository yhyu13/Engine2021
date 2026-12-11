#!/usr/bin/env python3
"""Asset/binary budget and cold-start report (AF-046)."""
import argparse
import json
import os
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def dir_stats(path):
    total = 0
    count = 0
    for base, _, files in os.walk(path):
        for name in files:
            try:
                total += os.path.getsize(os.path.join(base, name))
                count += 1
            except OSError:
                pass
    return total, count


def measure_load_ms():
    req = '{"jsonrpc":"2.0","id":1,"method":"session.handshake"}\n'
    start = time.monotonic()
    proc = subprocess.Popen(
        ["./run-linux.sh", "--agent"],
        cwd=os.path.join(ROOT, "samples/demo"),
        stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
        text=True)
    try:
        proc.stdin.write(req)
        proc.stdin.flush()
        line = proc.stdout.readline()
        elapsed = time.monotonic() - start
        proc.stdin.write('{"jsonrpc":"2.0","id":2,"method":"engine.quit"}\n')
        proc.stdin.flush()
        proc.wait(timeout=30)
        if not line.strip():
            return None
        return elapsed * 1000.0
    except Exception:
        proc.kill()
        return None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--json", action="store_true")
    ap.add_argument("--no-load", action="store_true")
    args = ap.parse_args()

    asset_root = os.path.join(ROOT, "samples/demo/bin/Debug/asset")
    binary = os.path.join(ROOT, "samples/demo/bin/Debug/Demo")
    report = {"binary": {}, "asset_total": {}, "asset_groups": {}, "load_ms": None}
    if os.path.exists(binary):
        size = os.path.getsize(binary)
        report["binary"] = {"bytes": size, "mb": round(size / 1048576.0, 1)}
    total, count = dir_stats(asset_root)
    report["asset_total"] = {"bytes": total, "count": count, "mb": round(total / 1048576.0, 1)}
    if os.path.isdir(asset_root):
        for name in sorted(os.listdir(asset_root)):
            p = os.path.join(asset_root, name)
            if os.path.isdir(p):
                s, c = dir_stats(p)
                report["asset_groups"][name] = {"bytes": s, "count": c, "mb": round(s / 1048576.0, 1)}
    if not args.no_load:
        report["load_ms"] = measure_load_ms()

    if args.json:
        print(json.dumps(report, indent=2))
    else:
        print(f"binary: {report['binary'].get('mb', 0)} MB")
        print(f"assets: {report['asset_total']['mb']} MB across {report['asset_total']['count']} files")
        for name, g in report["asset_groups"].items():
            print(f"  {name:12s} {g['mb']:8.1f} MB  {g['count']} files")
        if report["load_ms"] is not None:
            print(f"cold start to handshake: {report['load_ms']:.0f} ms")
    return 0


if __name__ == "__main__":
    sys.exit(main())
