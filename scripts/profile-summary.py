#!/usr/bin/env python3
"""Summarize gprof flat profiles into per-frame hot-spot tables.

Input is the text written by `gprof -b -p <binary> gmon.out`. Only the flat
profile is parsed; the call graph is ignored. All percentages are the ones
gprof printed (share of sampled CPU, not share of wall time), and call counts
are divided by --frames to give calls per rendered frame.

Usage:
    scripts/profile-summary.py --frames 1500 --top 10 /tmp/gprof-edit5.txt
    scripts/profile-summary.py --frames 1500 --json out.json FILE [FILE...]

The gprof sampling floor is 0.01 s, so a 2 s run has ~200 samples and 1% is
roughly one sample. Treat differences below 1% point as noise.
"""

import argparse
import json
import re
import sys

# %time cumulative self [calls self_us total_us] name
FLAT = re.compile(r"^\s*(\d+\.\d+)\s+(\d+\.\d+)\s+(\d+\.\d+)\s+(.*)$")

# Coarse buckets used in the report. First matching pattern wins.
GROUPS = [
    ("Shadow pass", ("BeginShadowing",)),
    ("Frustum culling", ("VFCTest", "ViewFrustum", "AABB::", "Plane::Distance")),
    ("Transforms", ("SetRotation", "SetScale", "SetTranslation", "ToTransformMatrix",
                    "FromAxisRot", "ToQuaternion", "GetRotation", "GetModelTr",
                    "GetPrevModelTr", "SetParentModelTr", "Transform3DCom")),
    ("ECS + guards", ("GetComponent", "atomic_flag_guard", "EntityDecorator",
                      "ComponentDecorator")),
    ("Particles", ("ParticleSystem3D", "Particle3D", "Particle3DCom", "SortDepth",
                   "introsort_loop")),
    ("Render batching", ("_BeginRenderBatch", "_EndRenderBatch", "Renderer3D::Draw",
                         "RenderOpaqueObj", "Scene3DComSys")),
    ("Allocation", ("Allocator::Allocate", "MemoryManager::Allocate", "_M_realloc_insert")),
    ("Physics", ("Scene::Solve", "RigidBody", "Body3DComSys")),
    ("ImGui", ("ImFont::RenderText", "ImDrawList")),
    ("Frame pacing", ("FramerateController::FrameEnd",)),
]


def parse_flat(path):
    rows, total = [], 0.0
    in_flat = False
    for line in open(path, encoding="utf-8", errors="replace"):
        if line.startswith("Flat profile:"):
            in_flat = True
            continue
        if not in_flat:
            continue
        if line.strip() and not line.strip()[0].isdigit():
            continue
        m = FLAT.match(line.rstrip("\n"))
        if not m:
            continue
        pct, cum, self_s, rest = float(m.group(1)), float(m.group(2)), float(m.group(3)), m.group(4)
        if rest[:1].isdigit():
            parts = rest.split(None, 3)
            if len(parts) < 4:
                continue
            calls, self_us, total_us, name = int(parts[0]), float(parts[1]), float(parts[2]), parts[3]
        else:
            calls, self_us, total_us, name = 0, 0.0, 0.0, rest
        rows.append({"pct": pct, "cum": cum, "self_s": self_s, "calls": calls,
                     "self_us": self_us, "total_us": total_us, "name": name})
        total = cum
    return rows, total


def group_of(name):
    for label, needles in GROUPS:
        if any(n in name for n in needles):
            return label
    return "Other"


def summarize(path, frames, top):
    rows, total = parse_flat(path)
    if not rows:
        raise SystemExit(f"no flat profile rows in {path}")
    rows.sort(key=lambda r: r["pct"], reverse=True)
    for r in rows:
        r["calls_per_frame"] = r["calls"] / frames if frames else 0.0
        r["group"] = group_of(r["name"])
    groups = {}
    for r in rows:
        g = groups.setdefault(r["group"], {"pct": 0.0, "calls": 0})
        g["pct"] += r["pct"]
        g["calls"] += r["calls"]
    # BeginShadowing's `total_us` covers the whole shadow callback, so it is a
    # better estimate of the shadow pass than its self time.
    shadow_us = sum(r["total_us"] for r in rows if "BeginShadowing" in r["name"] and r["calls"])
    return {"file": path, "frames": frames, "sampled_seconds": total,
            "rows": rows, "top": rows[:top], "groups": groups,
            "shadow_us_per_frame": shadow_us}


def md_table(top):
    out = ["| # | Function | Self % | self µs/call | calls/frame | group |",
           "|---|---|---|---|---|---|"]
    for i, r in enumerate(top, 1):
        out.append(f"| {i} | `{r['name'][:78]}` | {r['pct']:.2f} | {r['self_us']:.2f} "
                   f"| {r['calls_per_frame']:.0f} | {r['group']} |")
    return "\n".join(out)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("files", nargs="+")
    ap.add_argument("--frames", type=int, default=1500)
    ap.add_argument("--top", type=int, default=10)
    ap.add_argument("--json")
    args = ap.parse_args()

    results = [summarize(p, args.frames, args.top) for p in args.files]
    for res in results:
        print(f"\n## {res['file']}  ({res['sampled_seconds']:.2f} s sampled, "
              f"{res['frames']} frames)\n")
        print(md_table(res["top"]))
        print("\n| Group | sampled % | calls/frame |\n|---|---|---|")
        for label, g in sorted(res["groups"].items(), key=lambda kv: kv[1]["pct"], reverse=True):
            print(f"| {label} | {g['pct']:.2f} | {g['calls'] / args.frames:.0f} |")
        print(f"\nShadow callback: {res['shadow_us_per_frame']:.1f} µs/frame")
    if args.json:
        with open(args.json, "w") as fh:
            json.dump(results, fh, indent=2)
        print(f"\nwrote {args.json}")


if __name__ == "__main__":
    main()
