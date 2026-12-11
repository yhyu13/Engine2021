#!/usr/bin/env python3
"""Record/replay test (AF-004/053): patch, export journal, replay in a fresh process."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from agent_client import Agent, RunnerError  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
JOURNAL = "captures/journal_test.json"
OPS = [{"entity": 4, "component": "Transform3DCom", "field": "position", "value": [0, -10, 0]}]


def main():
    try:
        a = Agent(ROOT, log_path=os.path.join(ROOT, "samples/demo/bin/Debug/replay_a.log"))
        try:
            a.call("scene.patch", {"ops": OPS})
            exported = a.call("journal.export", {"path": JOURNAL})
        finally:
            a.close()

        b = Agent(ROOT, log_path=os.path.join(ROOT, "samples/demo/bin/Debug/replay_b.log"))
        try:
            replayed = b.call("journal.replay", {"path": JOURNAL})
            final = b.call("scene.hash")
        finally:
            b.close()

        expected = exported["world_hash"]
        if replayed["replayed"] != 1:
            raise RunnerError(f"expected 1 replayed patch, got {replayed['replayed']}")
        if replayed["hash"] != expected:
            raise RunnerError(f"replay hash {replayed['hash']} != recorded {expected}")
        if final["hash"] != expected:
            raise RunnerError(f"post-replay hash {final['hash']} != recorded {expected}")
        print(f"PASS: replay reproduced {expected} in a fresh process")
        return 0
    except RunnerError as e:
        print(f"FAIL: {e}")
        return 1
    except Exception as e:
        print(f"FAIL: {type(e).__name__}: {e}")
        return 1


if __name__ == "__main__":
    sys.exit(main())
