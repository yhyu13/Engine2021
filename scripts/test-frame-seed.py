#!/usr/bin/env python3
"""Per-frame seed determinism (AF-073): same base seed and step count produce
the same fx-stream draws in two fresh processes."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from agent_client import Agent, RunnerError  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def run(tag):
    a = Agent(ROOT, log_path=os.path.join(ROOT, f"samples/demo/bin/Debug/frame_seed_{tag}.log"))
    try:
        a.call("frame.seed", {"seed": 7})
        a.call("time.step", {"frames": 2})
        return a.call("rng.draw", {"stream": "fx", "count": 4})["values"]
    finally:
        a.close()


def main():
    try:
        first, second = run("a"), run("b")
        if first != second:
            raise RunnerError(f"frame-seeded draws differ: {first} vs {second}")
        if len(first) != 4:
            raise RunnerError("expected 4 draws")
        print(f"PASS: frame seed reproduced 4 fx draws across two processes")
        return 0
    except RunnerError as e:
        print(f"FAIL: {e}")
        return 1
    except Exception as e:
        print(f"FAIL: {type(e).__name__}: {e}")
        return 1


if __name__ == "__main__":
    sys.exit(main())
