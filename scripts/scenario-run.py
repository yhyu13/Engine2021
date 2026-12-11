#!/usr/bin/env python3
"""Run a JSON agent scenario against Engine2021 (AF-050/051).

Scenario schema:
{
  "name": "smoke",
  "steps": [
    {"tool": "scene.hash", "save": "boot"},
    {"tool": "time.step", "params": {"frames": 1},
     "expect": {"path": "frames", "op": "eq", "value": 1}},
    {"tool": "scene.hash", "expect": {"path": "hash", "op": "eq", "ref": "boot.hash"}},
    {"tool": "frame.capture", "params": {"path": "captures/s.png"}},
    {"tool": "nope.missing", "expect_error": "not_implemented"}
  ]
}

Supported ops: eq, ne, gt, lt, ge, le, contains.
Paths are dot-separated; refs read a previously saved result by name.
"""
import argparse
import json
import os
import select
import subprocess
import sys
import time


class RunnerError(Exception):
    pass


def get_path(obj, path):
    cur = obj
    for part in path.split("."):
        if part == "#":
            if not isinstance(cur, (list, dict)):
                raise RunnerError(f"cannot count '{path}'")
            cur = len(cur)
            continue
        if isinstance(cur, dict):
            if part not in cur:
                raise RunnerError(f"missing field '{path}'")
            cur = cur[part]
        elif isinstance(cur, list):
            try:
                cur = cur[int(part)]
            except (ValueError, IndexError):
                raise RunnerError(f"bad list index in '{path}'")
        else:
            raise RunnerError(f"cannot descend into '{path}'")
    return cur


class Agent:
    def __init__(self, root):
        self.root = root
        self.next_id = 1
        self.saved = {}
        self.log_path = os.path.join(root, "samples/demo/bin/Debug/scenario_engine.log")
        self.proc = subprocess.Popen(
            ["./run-linux.sh", "--agent"],
            cwd=os.path.join(root, "samples/demo"),
            stdin=subprocess.PIPE, stdout=subprocess.PIPE,
            stderr=open(self.log_path, "wb"),
            text=True)

    def close(self):
        try:
            if self.proc.poll() is None:
                self.request("engine.quit", {}, timeout=30)
        except Exception:
            pass
        try:
            self.proc.wait(timeout=20)
        except Exception:
            self.proc.kill()

    def _read_line(self, deadline):
        fd = self.proc.stdout.fileno()
        while True:
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                raise RunnerError("timed out waiting for a reply")
            ready, _, _ = select.select([fd], [], [], remaining)
            if not ready:
                continue
            line = self.proc.stdout.readline()
            if not line:
                raise RunnerError(f"engine exited early (rc={self.proc.poll()}, log={self.log_path})")
            line = line.strip()
            if line:
                return json.loads(line)

    def request(self, tool, params, timeout=120):
        req_id = self.next_id
        self.next_id += 1
        req = {"jsonrpc": "2.0", "id": req_id, "method": tool, "params": params}
        self.proc.stdin.write(json.dumps(req) + "\n")
        self.proc.stdin.flush()
        deadline = time.monotonic() + timeout
        while True:
            msg = self._read_line(deadline)
            if msg.get("id") == req_id:
                return msg


def check(expect, result, saved):
    path = expect["path"]
    actual = get_path(result, path)
    if "ref" in expect:
        expected = get_path(saved[expect["ref"].split(".")[0]], ".".join(expect["ref"].split(".")[1:]))
    else:
        expected = expect.get("value")
    op = expect.get("op", "eq")
    ok = {
        "eq": lambda: actual == expected,
        "ne": lambda: actual != expected,
        "gt": lambda: actual > expected,
        "lt": lambda: actual < expected,
        "ge": lambda: actual >= expected,
        "le": lambda: actual <= expected,
        "contains": lambda: expected in actual,
    }[op]()
    if not ok:
        raise RunnerError(f"expect {path} {op} {expected!r}, got {actual!r}")


def run(scenario, root, verbose):
    steps = scenario.get("steps", [])
    if not steps:
        raise RunnerError("scenario has no steps")
    agent = Agent(root)
    passed = 0
    try:
        for i, step in enumerate(steps, 1):
            tool = step["tool"]
            params = step.get("params", {})
            msg = agent.request(tool, params)
            if verbose:
                print(f"[{i}/{len(steps)}] {tool} -> {json.dumps(msg)[:200]}")

            if "expect_error" in step:
                err = msg.get("error")
                if not err:
                    raise RunnerError(f"{tool}: expected error {step['expect_error']}, got result")
                if err.get("code") != step["expect_error"]:
                    raise RunnerError(f"{tool}: expected {step['expect_error']}, got {err.get('code')}")
                passed += 1
                continue

            if "error" in msg:
                raise RunnerError(f"{tool}: {msg['error'].get('code')}: {msg['error'].get('message')}")

            result = msg.get("result")
            if "save" in step:
                agent.saved[step["save"]] = result
            if "expect" in step:
                check(step["expect"], result, agent.saved)
            passed += 1
    finally:
        agent.close()
    return passed


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("scenario")
    ap.add_argument("--root", default=os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    ap.add_argument("--verbose", action="store_true")
    args = ap.parse_args()

    with open(args.scenario) as f:
        scenario = json.load(f)
    name = scenario.get("name", os.path.basename(args.scenario))
    try:
        passed = run(scenario, args.root, args.verbose)
    except RunnerError as e:
        print(f"FAIL: {name}: {e}")
        return 1
    except Exception as e:
        print(f"FAIL: {name}: {type(e).__name__}: {e}")
        return 1
    print(f"PASS: {name}: {passed} steps")
    return 0


if __name__ == "__main__":
    sys.exit(main())
