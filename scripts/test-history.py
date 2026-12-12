#!/usr/bin/env python3
"""History ring test (AF-061 partial): capture, mutate, restore, verify count."""
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from agent_client import Agent, RunnerError  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def history(*args):
    out = subprocess.run([sys.executable, os.path.join(ROOT, "scripts/history.py"), *args],
                         capture_output=True, text=True)
    if out.returncode != 0:
        raise RunnerError(out.stdout.strip() + out.stderr.strip())
    return out.stdout.strip()


def main():
    try:
        capture = history("capture", "test_base")
        if "entities" not in capture:
            raise RunnerError(capture)

        a = Agent(ROOT, log_path=os.path.join(ROOT, "samples/demo/bin/Debug/history_test.log"))
        try:
            a.call("session.grant", {"tier": "destructive"})
            a.call("scene.delete", {"entity": 5, "mode": "subtree"})
            before = a.call("scene.snapshot")["entities"]
        finally:
            a.close()
        if len(before) >= 57:
            raise RunnerError("delete did not reduce entity count")

        restore = history("restore", "test_base")
        if "loaded=" not in restore:
            raise RunnerError(restore)

        b = Agent(ROOT, log_path=os.path.join(ROOT, "samples/demo/bin/Debug/history_test2.log"))
        try:
            after = b.call("scene.snapshot")["entities"]
            check = b.call("scene.check_refs")
        finally:
            b.close()
        if len(after) != 57:
            raise RunnerError(f"restored count {len(after)} != 57")
        if not check["ok"]:
            raise RunnerError(f"restored graph invalid: {check['issues'][:3]}")
        print(f"PASS: history restored {len(before)} -> 57 entities with a valid graph")
        return 0
    except RunnerError as e:
        print(f"FAIL: {e}")
        return 1
    except Exception as e:
        print(f"FAIL: {type(e).__name__}: {e}")
        return 1


if __name__ == "__main__":
    sys.exit(main())
