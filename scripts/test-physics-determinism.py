#!/usr/bin/env python3
"""Fixed-step simulation determinism (AF-052).

Runs 60 fixed 1/60 s steps in two fresh processes and compares the world hash.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from agent_client import Agent, RunnerError  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FRAMES = 60
DT = 1.0 / 60.0


def run_once(tag):
    a = Agent(ROOT, log_path=os.path.join(ROOT, f"samples/demo/bin/Debug/phys_{tag}.log"))
    try:
        a.call("time.step", {"frames": FRAMES, "dt": DT}, timeout=300)
        return a.call("scene.hash")
    finally:
        a.close()


def main():
    try:
        first = run_once("a")
        second = run_once("b")
        if first["hash"] != second["hash"]:
            raise RunnerError(f"hashes differ: {first['hash']} vs {second['hash']}")
        if first["entities"] != second["entities"]:
            raise RunnerError("entity counts differ")
        print(f"PASS: {FRAMES} fixed steps reproduced {first['hash']} in two processes")
        return 0
    except RunnerError as e:
        print(f"FAIL: {e}")
        return 1
    except Exception as e:
        print(f"FAIL: {type(e).__name__}: {e}")
        return 1


if __name__ == "__main__":
    sys.exit(main())
