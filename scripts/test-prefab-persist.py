#!/usr/bin/env python3
"""Prefab override persistence + unpack (AF-024): name/position survive reload."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from agent_client import Agent, RunnerError  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SAVE = "captures/prefab_persist_world.json"


def main():
    try:
        a = Agent(ROOT, log_path=os.path.join(ROOT, "samples/demo/bin/Debug/prefab_a.log"))
        try:
            inst = a.call("entity.instantiate", {"prefab": "cube", "name": "cube_inst", "position": [1, 2, 3]})
            a.call("scene.patch", {"ops": [{"entity": inst["entity"], "component": "IDNameCom",
                                            "field": "name", "value": "cube_renamed"}]})
            a.call("scene.save", {"path": SAVE})
        finally:
            a.close()

        b = Agent(ROOT, log_path=os.path.join(ROOT, "samples/demo/bin/Debug/prefab_b.log"))
        try:
            b.call("session.grant", {"tier": "destructive"})
            loaded = b.call("scene.load", {"path": SAVE}, timeout=180)
            found = b.call("entity.find_name", {"name": "cube_renamed"})
            info = b.call("entity.info", {"entity": found["entity"]})
            unpacked = b.call("entity.unpack", {"entity": found["entity"]})
        finally:
            b.close()

        if loaded["missing_prefabs"] != 0:
            raise RunnerError(f"missing prefabs: {loaded['missing_prefabs']}")
        pos = info.get("position")
        if not pos or any(abs(p - e) > 1e-3 for p, e in zip(pos, [1, 2, 3])):
            raise RunnerError(f"override position not preserved: {pos}")
        if not unpacked.get("unpacked"):
            raise RunnerError("unpack failed")
        print(f"PASS: prefab override survived reload (id {found['entity']}, position {pos})")
        return 0
    except RunnerError as e:
        print(f"FAIL: {e}")
        return 1
    except Exception as e:
        print(f"FAIL: {type(e).__name__}: {e}")
        return 1


if __name__ == "__main__":
    sys.exit(main())
