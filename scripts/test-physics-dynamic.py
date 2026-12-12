#!/usr/bin/env python3
"""Dynamic-body physics determinism (AF-052): spawn a moving sphere, step 30,
compare hashes across two processes."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from agent_client import Agent, RunnerError  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SPAWN = {"name": "phys_sphere", "kind": "physics", "prefab": "sphere",
         "type": 3, "position": [0, 5, 0], "velocity": [1, 0, 0], "mass": 1}


def run(tag):
    a = Agent(ROOT, log_path=os.path.join(ROOT, f"samples/demo/bin/Debug/phys_dyn_{tag}.log"))
    try:
        boot = a.call("scene.hash")
        a.call("entity.spawn", SPAWN)
        a.call("time.step", {"frames": 30, "dt": 1.0 / 60.0}, timeout=180)
        return boot["hash"], a.call("scene.hash")
    finally:
        a.close()


def main():
    try:
        boot1, after1 = run("a")
        boot2, after2 = run("b")
        if boot1 != boot2:
            raise RunnerError(f"boot hashes differ: {boot1} vs {boot2}")
        if after1["hash"] != after2["hash"]:
            raise RunnerError(f"physics hashes differ: {after1['hash']} vs {after2['hash']}")
        if after1["hash"] == boot1:
            raise RunnerError("dynamic body did not change the world hash")
        if after1["entities"] != boot1 and after1["entities"] != 58:
            raise RunnerError(f"unexpected entity count {after1['entities']}")
        print(f"PASS: dynamic body reproduced {after1['hash']} across two processes")
        return 0
    except RunnerError as e:
        print(f"FAIL: {e}")
        return 1
    except Exception as e:
        print(f"FAIL: {type(e).__name__}: {e}")
        return 1


if __name__ == "__main__":
    sys.exit(main())
