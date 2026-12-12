#!/usr/bin/env python3
"""Async job test (AF-017): submit asset.hash/list, wait, compare with sync stat."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from agent_client import Agent, RunnerError  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def main():
    a = Agent(ROOT, log_path=os.path.join(ROOT, "samples/demo/bin/Debug/jobs.log"))
    try:
        submit = a.call("jobs.submit", {"tool": "asset.hash", "params": {"path": "Demo"}})
        job_id = submit["job"]
        status = a.call("jobs.wait", {"job": job_id, "timeout_ms": 20000})
        if status["state"] != "done":
            raise RunnerError(f"hash job ended {status['state']}: {status.get('error')}")
        sync = a.call("asset.stat", {"path": "Demo"})
        if status["result"]["hash"] != sync["hash"]:
            raise RunnerError("async hash differs from asset.stat")

        submit = a.call("jobs.submit", {"tool": "asset.list",
                                        "params": {"dir": "asset/scene", "limit": 5}})
        job_id = submit["job"]
        a.call("jobs.status", {"job": job_id})
        a.call("jobs.cancel", {"job": job_id})
        status = a.call("jobs.wait", {"job": job_id, "timeout_ms": 10000})
        if status["state"] != "done" or len(status["result"]["files"]) != 5:
            raise RunnerError(f"list job did not return 5 files: {status}")

        print(f"PASS: async hash matched {sync['hash']}; list returned 5 files")
        return 0
    except RunnerError as e:
        print(f"FAIL: {e}")
        return 1
    except Exception as e:
        print(f"FAIL: {type(e).__name__}: {e}")
        return 1
    finally:
        a.close()


if __name__ == "__main__":
    sys.exit(main())
