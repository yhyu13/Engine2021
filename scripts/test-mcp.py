#!/usr/bin/env python3
"""MCP bridge test (AF-002): initialize, tools/list, tools/call."""
import json
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def main():
    proc = subprocess.Popen(
        [sys.executable, os.path.join(ROOT, "scripts/mcp-server.py")],
        stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
        text=True)
    try:
        def send(obj):
            proc.stdin.write(json.dumps(obj) + "\n")
            proc.stdin.flush()

        def read():
            line = proc.stdout.readline()
            if not line:
                raise RuntimeError("MCP server exited: " + proc.stderr.read()[-400:])
            return json.loads(line)

        send({"jsonrpc": "2.0", "id": 1, "method": "initialize", "params": {}})
        init = read()
        assert init["result"]["protocolVersion"].startswith("2024")

        send({"jsonrpc": "2.0", "method": "notifications/initialized"})
        send({"jsonrpc": "2.0", "id": 2, "method": "tools/list"})
        tools = read()
        assert len(tools["result"]["tools"]) >= 50, len(tools["result"]["tools"])

        send({"jsonrpc": "2.0", "id": 3, "method": "tools/call",
              "params": {"name": "scene.hash", "arguments": {}}})
        call = read()
        assert not call["result"]["isError"], call
        text = call["result"]["content"][0]["text"]
        assert "hash" in text and "entities" in text
        print(f"PASS: MCP bridge exposed {len(tools['result']['tools'])} tools and called scene.hash")
        return 0
    except Exception as e:
        print(f"FAIL: {type(e).__name__}: {e}")
        return 1
    finally:
        try:
            proc.stdin.close()
        except Exception:
            pass
        try:
            proc.wait(timeout=20)
        except Exception:
            proc.kill()


if __name__ == "__main__":
    sys.exit(main())
