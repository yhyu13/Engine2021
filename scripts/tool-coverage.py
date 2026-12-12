#!/usr/bin/env python3
"""Contract-test coverage over the live tool registry (AF-062).

A tool counts as covered when its name appears in a scenario, test script, or
tooling script. Requires >=90% coverage.
"""
import glob
import json
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def main():
    out = subprocess.run([os.path.join(ROOT, "scripts/engine-call.sh"), "tools.list", "{}"],
                         capture_output=True, text=True)
    if out.returncode != 0:
        print("FAIL: could not list tools")
        return 1
    reply = json.loads([l for l in out.stdout.splitlines() if l.strip()][-1])
    tools = [t["name"] for t in reply["result"]["tools"]]

    text = ""
    for pattern in ["specs/**/*.json", "scripts/*.sh", "scripts/*.py", "tests/**/*.sh"]:
        for f in glob.glob(os.path.join(ROOT, pattern), recursive=True):
            try:
                text += open(f, errors="ignore").read()
            except OSError:
                pass
    covered = [t for t in tools if t in text]
    missing = [t for t in tools if t not in text]
    pct = 100.0 * len(covered) / len(tools)
    print(f"tool coverage: {len(covered)}/{len(tools)} ({pct:.1f}%)")
    if missing:
        print("missing:", ", ".join(missing))
    return 0 if pct >= 90.0 else 1


if __name__ == "__main__":
    sys.exit(main())
