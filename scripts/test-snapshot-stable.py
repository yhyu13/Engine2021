#!/usr/bin/env python3
"""Stable, merge-friendly scene serialization (AF-096): two boots must produce
byte-identical entity arrays with deterministic key/array order."""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from agent_client import Agent, RunnerError  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def snapshot(agent):
    snap = agent.call("scene.snapshot")
    return json.dumps(snap["entities"], sort_keys=True, separators=(",", ":"))


def main():
    try:
        a = Agent(ROOT, log_path=os.path.join(ROOT, "samples/demo/bin/Debug/snap_a.log"))
        try:
            first = snapshot(a)
        finally:
            a.close()

        b = Agent(ROOT, log_path=os.path.join(ROOT, "samples/demo/bin/Debug/snap_b.log"))
        try:
            second = snapshot(b)
        finally:
            b.close()

        if first != second:
            for i, (x, y) in enumerate(zip(first, second)):
                if x != y:
                    raise RunnerError(f"snapshot differs at byte {i}: {first[i:i+80]!r} vs {second[i:i+80]!r}")
            raise RunnerError(f"snapshot length differs: {len(first)} vs {len(second)}")
        data = json.loads(first)
        if not data:
            raise RunnerError("empty snapshot")
        print(f"PASS: {len(data)} entities serialized identically across two boots ({len(first)} bytes)")
        return 0
    except RunnerError as e:
        print(f"FAIL: {e}")
        return 1
    except Exception as e:
        print(f"FAIL: {type(e).__name__}: {e}")
        return 1


if __name__ == "__main__":
    sys.exit(main())
