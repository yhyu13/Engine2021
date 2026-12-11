#!/usr/bin/env python3
"""Performance regression gate (AF-056).

Boots the agent, steps 30 frames, and compares metrics against a baseline:
draw_calls within 10%, gpu_frame_ms and frame_ms within 50% (debug-render noise).
"""
import argparse
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from agent_client import Agent, RunnerError  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEFAULT_BASELINE = os.path.join(ROOT, "perf_baseline.json")


def measure():
    a = Agent(ROOT, log_path=os.path.join(ROOT, "samples/demo/bin/Debug/perf.log"))
    try:
        a.call("time.step", {"frames": 30}, timeout=300)
        return a.call("metrics.snapshot")
    finally:
        a.close()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--baseline", default=DEFAULT_BASELINE)
    ap.add_argument("--update", action="store_true")
    ap.add_argument("--json", action="store_true")
    args = ap.parse_args()

    current = measure()
    if args.update or not os.path.exists(args.baseline):
        with open(args.baseline, "w") as f:
            json.dump(current, f, indent=2)
        print(f"baseline written to {args.baseline}")
        return 0

    baseline = json.load(open(args.baseline))
    checks = [("draw_calls", 1.10), ("gpu_frame_ms", 1.50), ("frame_ms", 1.50)]
    issues = []
    for key, factor in checks:
        base = float(baseline.get(key, 0.0))
        now = float(current.get(key, 0.0))
        if base > 0 and now > base * factor:
            issues.append(f"{key}: {now:.2f} > {base:.2f} * {factor}")
    report = {"ok": not issues, "issues": issues,
              "baseline": {k: baseline.get(k) for k, _ in checks},
              "current": {k: current.get(k) for k, _ in checks}}
    if args.json:
        print(json.dumps(report, indent=2))
    else:
        for key, _ in checks:
            print(f"{key}: baseline {baseline.get(key)} current {current.get(key)}")
    if issues:
        print("PERF: FAIL")
        for i in issues:
            print("  " + i)
        return 1
    print("PERF: PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
