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
    {"tool": "nope.missing", "expect_error": "not_implemented"}
  ]
}
Ops: eq, ne, gt, lt, ge, le, contains. Path '#' returns a length.
"""
import argparse
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from agent_client import Agent, RunnerError, get_path  # noqa: E402


def check(expect, result, saved):
    path = expect["path"]
    actual = get_path(result, path)
    if "ref" in expect:
        ref_name, _, ref_path = expect["ref"].partition(".")
        expected = get_path(saved[ref_name], ref_path)
    else:
        expected = expect.get("value")
    op = expect.get("op", "eq")
    ops = {
        "eq": lambda: actual == expected,
        "ne": lambda: actual != expected,
        "gt": lambda: actual > expected,
        "lt": lambda: actual < expected,
        "ge": lambda: actual >= expected,
        "le": lambda: actual <= expected,
        "contains": lambda: expected in actual,
    }
    if op not in ops:
        raise RunnerError(f"unknown op '{op}'")
    if not ops[op]():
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
            msg = agent.request(tool, step.get("params", {}))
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
