#!/usr/bin/env python3
"""Render pass graph validator (AF-058).

Input JSON:
{"passes":[{"name":"shadow","reads":["depth"],"writes":["shadowMap"]},
           {"name":"shading","reads":["shadowMap"],"writes":["color"]}]}

Checks: every read has a producer earlier in the list, no resource is written
twice, and there are no dependency cycles. Issues name the pass and resource.
"""
import argparse
import json
import sys


def validate(doc):
    passes = doc.get("passes")
    if not isinstance(passes, list) or not passes:
        return [{"node": None, "resource": None, "message": "passes must be a non-empty array"}]

    issues = []
    producers = {}
    writers = {}
    edges = {}
    names = set()

    for index, p in enumerate(passes):
        name = p.get("name", f"pass[{index}]")
        if name in names:
            issues.append({"node": name, "resource": None, "message": "duplicate pass name"})
        names.add(name)
        edges.setdefault(name, set())
        for res in p.get("writes", []):
            if res in writers:
                issues.append({"node": name, "resource": res,
                               "message": f"resource already written by '{writers[res]}'"})
            writers[res] = name
            producers[res] = name
        for res in p.get("reads", []):
            if res not in producers:
                issues.append({"node": name, "resource": res,
                               "message": "resource read before any pass writes it"})
            else:
                edges[producers[res]].add(name)

    # cycle detection (DFS)
    state = {}

    def visit(node, stack):
        if state.get(node) == 1:
            cycle = stack[stack.index(node):] + [node]
            issues.append({"node": node, "resource": None,
                           "message": "dependency cycle: " + " -> ".join(cycle)})
            return True
        if state.get(node) == 2:
            return False
        state[node] = 1
        for dep in edges.get(node, ()):
            if visit(dep, stack + [node]):
                return True
        state[node] = 2
        return False

    for name in list(edges):
        if visit(name, []):
            break
    return issues


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("graph")
    ap.add_argument("--json", action="store_true")
    args = ap.parse_args()
    try:
        doc = json.load(open(args.graph))
    except Exception as e:
        print(f"FAIL: cannot parse graph: {e}")
        return 1
    issues = validate(doc)
    if args.json:
        print(json.dumps({"ok": not issues, "issues": issues}, indent=2))
    else:
        for issue in issues:
            print(f"FAIL: {issue['node']} / {issue['resource']}: {issue['message']}")
        print("RENDER GRAPH: PASS" if not issues else f"RENDER GRAPH: FAIL ({len(issues)} issues)")
    return 0 if not issues else 1


if __name__ == "__main__":
    sys.exit(main())
