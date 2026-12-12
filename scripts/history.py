#!/usr/bin/env python3
"""File-based world snapshot ring for agents (AF-061 partial).

Subcommands: capture <name>, list, restore <name>.
Snapshots are scene.save files under captures/history (max 20, oldest pruned).
Restore changes entity ids, so it restores world contents, not a hash-identical
session.
"""
import argparse
import os
import re
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from agent_client import Agent, RunnerError  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HISTORY_DIR = os.path.join(ROOT, "samples/demo/bin/Debug/captures/history")
MAX_SNAPSHOTS = 20


def safe_name(name):
    if not re.fullmatch(r"[A-Za-z0-9_.-]{1,48}", name):
        raise RunnerError("name must match [A-Za-z0-9_.-]{1,48}")
    return name


def prune():
    files = sorted(
        (os.path.join(HISTORY_DIR, f) for f in os.listdir(HISTORY_DIR) if f.endswith(".json")),
        key=os.path.getmtime)
    while len(files) > MAX_SNAPSHOTS:
        os.remove(files.pop(0))


def cmd_capture(name):
    os.makedirs(HISTORY_DIR, exist_ok=True)
    path = os.path.join(HISTORY_DIR, safe_name(name) + ".json")
    a = Agent(ROOT, log_path=os.path.join(ROOT, "samples/demo/bin/Debug/history.log"))
    try:
        rel = os.path.relpath(path, os.path.join(ROOT, "samples/demo/bin/Debug"))
        result = a.call("scene.save", {"path": rel})
    finally:
        a.close()
    prune()
    print(f"captured {name}: {result['entities']} entities -> {path}")


def cmd_list():
    if not os.path.isdir(HISTORY_DIR):
        print("no snapshots")
        return
    files = sorted(os.listdir(HISTORY_DIR))
    for f in files:
        p = os.path.join(HISTORY_DIR, f)
        print(f"{f}\t{os.path.getsize(p)} bytes\t{time.ctime(os.path.getmtime(p))}")


def cmd_restore(name):
    path = os.path.join(HISTORY_DIR, safe_name(name) + ".json")
    if not os.path.exists(path):
        raise RunnerError(f"snapshot {name} not found")
    a = Agent(ROOT, log_path=os.path.join(ROOT, "samples/demo/bin/Debug/history.log"))
    try:
        a.call("session.grant", {"tier": "destructive"})
        rel = os.path.relpath(path, os.path.join(ROOT, "samples/demo/bin/Debug"))
        result = a.call("scene.load", {"path": rel}, timeout=180)
    finally:
        a.close()
    print(f"restored {name}: loaded={result['loaded']} deleted={result['deleted']} "
          f"missing_prefabs={result['missing_prefabs']} hash={result['hash']}")


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    cap = sub.add_parser("capture")
    cap.add_argument("name")
    sub.add_parser("list")
    res = sub.add_parser("restore")
    res.add_argument("name")
    args = ap.parse_args()
    try:
        if args.cmd == "capture":
            cmd_capture(args.name)
        elif args.cmd == "list":
            cmd_list()
        else:
            cmd_restore(args.name)
        return 0
    except RunnerError as e:
        print(f"FAIL: {e}")
        return 1
    except Exception as e:
        print(f"FAIL: {type(e).__name__}: {e}")
        return 1


if __name__ == "__main__":
    sys.exit(main())
