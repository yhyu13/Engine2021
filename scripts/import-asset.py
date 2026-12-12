#!/usr/bin/env python3
"""Headless asset import/inspection CLI (AF-037): JSON report + exit code."""
import json
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def main():
    if len(sys.argv) < 2:
        print("usage: import-asset.py <relative-asset-path> [--json]", file=sys.stderr)
        return 2
    path = sys.argv[1]
    params = json.dumps({"path": path})
    proc = subprocess.run([os.path.join(ROOT, "scripts/engine-call.sh"), "asset.inspect", params],
                          capture_output=True, text=True)
    if proc.returncode != 0:
        print(json.dumps({"ok": False, "error": proc.stderr.strip() or proc.stdout.strip()}))
        return 1
    line = [l for l in proc.stdout.splitlines() if l.strip()][-1]
    reply = json.loads(line)
    if "error" in reply:
        print(json.dumps({"ok": False, "error": reply["error"]}))
        return 1
    print(json.dumps(reply["result"]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
