#!/usr/bin/env python3
"""Fuzz scene.patch through the agent protocol (AF-054).

Sends a mix of valid and invalid patch ops to one engine session. Passes when
every case either applies or returns a structured validation error, the engine
stays alive, and the world still validates at the end.
"""
import argparse
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from agent_client import Agent, RunnerError, get_path  # noqa: E402

ALLOWED_ERRORS = {"invalid_patch", "invalid_params", "unknown_entity", "type_mismatch"}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--cases", type=int, default=40)
    ap.add_argument("--seed", type=int, default=1234)
    args = ap.parse_args()
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

    rng = random.Random(args.seed)
    agent = Agent(root, log_path=os.path.join(root, "samples/demo/bin/Debug/fuzz_engine.log"))
    try:
        snap = agent.call("scene.snapshot")
        entities = [e["id"] for e in snap["entities"] if "Transform3DCom" in e.get("components", {})]
        if not entities:
            print("FAIL: no patchable entities")
            return 1

        applied = rejected = 0
        for case in range(args.cases):
            kind = rng.random()
            eid = rng.choice(entities)
            if kind < 0.15:
                op = {"entity": 10_000_000 + case, "component": "Transform3DCom",
                      "field": "position", "value": [1, 2, 3]}
            elif kind < 0.30:
                op = {"entity": eid, "component": "Transform3DCom",
                      "field": "position", "value": "not-a-vector"}
            elif kind < 0.40:
                op = {"entity": eid, "component": "NoSuchComponent",
                      "field": "position", "value": [1, 2, 3]}
            else:
                pos = [round(rng.uniform(-50, 50), 3) for _ in range(3)]
                op = {"entity": eid, "component": "Transform3DCom",
                      "field": "position", "value": pos}

            msg = agent.request("scene.patch", {"ops": [op]})
            if "error" in msg:
                code = msg["error"].get("code")
                if code not in ALLOWED_ERRORS:
                    raise RunnerError(f"case {case}: unexpected error code {code}")
                rejected += 1
            else:
                applied += 1

        validate = agent.call("scene.validate")
        if not validate.get("ok"):
            raise RunnerError(f"world invalid after fuzz: {validate.get('issues')[:3]}")
        print(f"PASS: fuzz {args.cases} cases ({applied} applied, {rejected} rejected), "
              f"{validate.get('checked')} entities still valid")
        return 0
    except RunnerError as e:
        print(f"FAIL: {e}")
        return 1
    except Exception as e:
        print(f"FAIL: {type(e).__name__}: {e}")
        return 1
    finally:
        agent.close()


if __name__ == "__main__":
    sys.exit(main())
