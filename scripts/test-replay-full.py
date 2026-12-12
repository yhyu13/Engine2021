#!/usr/bin/env python3
"""Full replay (AF-053): patch + input + scheduled steps reproduce the hash."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from agent_client import Agent, RunnerError  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
JOURNAL = "captures/journal_full.json"


def main():
    try:
        a = Agent(ROOT, log_path=os.path.join(ROOT, "samples/demo/bin/Debug/replay_full_a.log"))
        try:
            a.call("scene.patch", {"ops": [{"path": "/entities/4/Transform3DCom/position", "value": [0, -10, 0]}]})
            a.call("input.key", {"key": 290, "action": "press"})
            a.call("time.step", {"frames": 5})
            a.call("input.key", {"key": 290, "action": "release"})
            exported = a.call("journal.export", {"path": JOURNAL})
        finally:
            a.close()

        b = Agent(ROOT, log_path=os.path.join(ROOT, "samples/demo/bin/Debug/replay_full_b.log"))
        try:
            replayed = b.call("journal.replay", {"path": JOURNAL}, timeout=240)
            final = b.call("scene.hash")
        finally:
            b.close()

        expected = exported["world_hash"]
        if replayed["replayed"] < 3:
            raise RunnerError(f"expected >=3 replayed entries, got {replayed['replayed']}")
        if replayed["hash"] != expected:
            raise RunnerError(f"replay hash {replayed['hash']} != recorded {expected}")
        if final["hash"] != expected:
            raise RunnerError(f"post-replay hash {final['hash']} != recorded {expected}")
        print(f"PASS: full replay reproduced {expected} ({replayed['replayed']} entries)")
        return 0
    except RunnerError as e:
        print(f"FAIL: {e}")
        return 1
    except Exception as e:
        print(f"FAIL: {type(e).__name__}: {e}")
        return 1


if __name__ == "__main__":
    sys.exit(main())
