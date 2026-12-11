"""Small Python client for Engine2021's line-delimited JSON-RPC agent mode."""
import json
import os
import select
import subprocess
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
    def __init__(self, root, log_path=None):
        self.root = root
        self.next_id = 1
        self.saved = {}
        self.log_path = log_path or os.path.join(
            root, "samples/demo/bin/Debug/agent_client.log")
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
                raise RunnerError(
                    f"engine exited early (rc={self.proc.poll()}, log={self.log_path})")
            line = line.strip()
            if line:
                return json.loads(line)

    def request(self, tool, params=None, timeout=120):
        req_id = self.next_id
        self.next_id += 1
        req = {"jsonrpc": "2.0", "id": req_id, "method": tool, "params": params or {}}
        self.proc.stdin.write(json.dumps(req) + "\n")
        self.proc.stdin.flush()
        deadline = time.monotonic() + timeout
        while True:
            msg = self._read_line(deadline)
            if msg.get("id") == req_id:
                return msg

    def call(self, tool, params=None, timeout=120):
        msg = self.request(tool, params, timeout)
        if "error" in msg:
            raise RunnerError(f"{tool}: {msg['error'].get('code')}: {msg['error'].get('message')}")
        return msg.get("result")
