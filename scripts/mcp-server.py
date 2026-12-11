#!/usr/bin/env python3
"""Minimal MCP stdio server bridging to Engine2021's agent JSON-RPC (AF-002).

Supports initialize, notifications/initialized, ping, tools/list and tools/call.
Messages are newline-delimited JSON-RPC 2.0 on stdin/stdout.
"""
import json
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


class Engine:
    def __init__(self):
        self.next_id = 1
        self.proc = subprocess.Popen(
            ["./run-linux.sh", "--agent"],
            cwd=os.path.join(ROOT, "samples/demo"),
            stdin=subprocess.PIPE, stdout=subprocess.PIPE,
            stderr=open(os.path.join(ROOT, "samples/demo/bin/Debug/mcp_engine.log"), "wb"),
            text=True)
        self.tools = []
        listing = self.call("tools.list", {})
        self.tools = listing.get("tools", [])

    def call(self, method, params):
        req_id = self.next_id
        self.next_id += 1
        self.proc.stdin.write(json.dumps({"jsonrpc": "2.0", "id": req_id,
                                          "method": method, "params": params}) + "\n")
        self.proc.stdin.flush()
        while True:
            line = self.proc.stdout.readline()
            if not line:
                raise RuntimeError("engine exited")
            line = line.strip()
            if not line:
                continue
            msg = json.loads(line)
            if msg.get("id") == req_id:
                if "error" in msg:
                    raise RuntimeError(msg["error"].get("message", "engine error"))
                return msg.get("result")

    def quit(self):
        try:
            self.call("engine.quit", {})
        except Exception:
            pass
        try:
            self.proc.wait(timeout=10)
        except Exception:
            self.proc.kill()


def respond(msg_id, result=None, error=None):
    out = {"jsonrpc": "2.0", "id": msg_id}
    if error is not None:
        out["error"] = error
    else:
        out["result"] = result
    sys.stdout.write(json.dumps(out) + "\n")
    sys.stdout.flush()


def main():
    engine = Engine()
    try:
        for line in sys.stdin:
            line = line.strip()
            if not line:
                continue
            msg = json.loads(line)
            method = msg.get("method")
            msg_id = msg.get("id")
            if method == "initialize":
                respond(msg_id, {"protocolVersion": "2024-11-05",
                                 "capabilities": {"tools": {}},
                                 "serverInfo": {"name": "Engine2021", "version": "0.1"}})
            elif method == "notifications/initialized":
                continue
            elif method == "ping":
                respond(msg_id, {})
            elif method == "tools/list":
                tools = []
                for t in engine.tools:
                    tools.append({"name": t.get("name"),
                                  "description": t.get("description", ""),
                                  "inputSchema": t.get("input_schema", {"type": "object"})})
                respond(msg_id, {"tools": tools})
            elif method == "tools/call":
                params = msg.get("params", {})
                name = params.get("name")
                args = params.get("arguments", {})
                try:
                    result = engine.call(name, args)
                    respond(msg_id, {"content": [{"type": "text",
                                                  "text": json.dumps(result)}],
                                     "isError": False})
                except Exception as e:
                    respond(msg_id, {"content": [{"type": "text", "text": str(e)}],
                                     "isError": True})
            elif msg_id is not None:
                respond(msg_id, error={"code": -32601, "message": f"unknown method {method}"})
    finally:
        engine.quit()
    return 0


if __name__ == "__main__":
    sys.exit(main())
