#!/usr/bin/env python3
"""Build the single-file personal workbench (past / present / future)."""
import base64
import datetime as dt
import json
import os
import re
import subprocess
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "DOC" / "workbench" / "workbench.html"
SHOT1 = ROOT / "samples/demo/bin/Debug/captures/ov_entity.png"
SHOT2 = ROOT / "samples/demo/bin/Debug/captures/wire_on.png"

CATEGORY = [
    (1, 20, "Control plane"), (21, 35, "World & scene"), (36, 47, "Assets"),
    (48, 62, "Simulation & tests"), (63, 74, "Rendering"), (75, 84, "Build & loop"),
    (85, 94, "Safety & determinism"), (95, 100, "Collaboration"),
]


def category(fid):
    for lo, hi, name in CATEGORY:
        if lo <= fid <= hi:
            return name
    return "Other"


def parse_status():
    rows = []
    for line in (ROOT / "DOC/features/STATUS.md").read_text().splitlines():
        m = re.match(r"\|\s*AF-(\d+)\s*\|\s*(.+?)\s*\|\s*(.+?)\s*\|", line)
        if not m:
            continue
        fid = int(m.group(1))
        raw = m.group(3)
        if raw.startswith("Done"):
            status = "done"
        elif raw.startswith("Partial"):
            status = "partial"
        else:
            status = "todo"
        note = raw[len("Done"):].strip(" ()") if status == "done" else ""
        rows.append({"id": fid, "name": m.group(2), "status": status,
                     "category": category(fid), "note": note})
    return rows


def run(*args, cwd=None):
    return subprocess.run(args, cwd=cwd, capture_output=True, text=True).stdout.strip()


def repos():
    roots = [Path("/media/home/hangyu5/Documents/Gitrepo-My"),
             Path("/media/home/hangyu5/Documents/Gitrepo-AI"),
             Path("/media/home/hangyu5/Documents/Gitrepo-Other"),
             Path("/media/home/hangyu5/Documents/Godot")]
    out = []
    for root in roots:
        if not root.is_dir():
            continue
        for p in sorted(root.iterdir()):
            if not (p / ".git").is_dir():
                continue
            last = run("git", "-C", str(p), "log", "-1", "--format=%cI|%s|%h")
            first = run("git", "-C", str(p), "log", "--reverse", "--format=%cI", "-1")
            count = run("git", "-C", str(p), "rev-list", "--count", "HEAD")
            branch = run("git", "-C", str(p), "rev-parse", "--abbrev-ref", "HEAD")
            if not last:
                continue
            date, subject, sha = last.split("|", 2)
            out.append({"name": p.name, "dir": str(p), "branch": branch,
                        "commits": int(count or 0), "first": first[:10],
                        "last": date[:10], "subject": subject, "sha": sha})
    out.sort(key=lambda r: r["last"], reverse=True)
    return out


def engine_history():
    log = run("git", "-C", str(ROOT), "log", "--format=%cI|%h|%s")
    commits = []
    for line in log.splitlines():
        date, sha, subject = line.split("|", 2)
        commits.append({"date": date[:10], "sha": sha, "subject": subject})
    dates = {}
    for c in commits:
        dates[c["date"]] = dates.get(c["date"], 0) + 1
    return commits, dates


def b64_thumb(path, width=1100):
    img = Image.open(path).convert("RGB")
    ratio = width / img.width
    img = img.resize((width, int(img.height * ratio)), Image.LANCZOS)
    import io
    buf = io.BytesIO()
    img.save(buf, "JPEG", quality=72)
    return "data:image/jpeg;base64," + base64.b64encode(buf.getvalue()).decode()


def main():
    features = parse_status()
    repo_data = repos()
    commits, date_counts = engine_history()
    head = run("git", "-C", str(ROOT), "rev-parse", "--short", "HEAD")
    origin = run("git", "-C", str(ROOT), "rev-parse", "--short", "origin/master")
    unpushed = run("git", "-C", str(ROOT), "rev-list", "--count", "origin/master..HEAD") or "0"

    stats = {
        "total": len(features),
        "done": sum(1 for f in features if f["status"] == "done"),
        "partial": sum(1 for f in features if f["status"] == "partial"),
        "todo": sum(1 for f in features if f["status"] == "todo"),
    }
    sync = {"head": head, "origin": origin, "clean": head == origin, "unpushed": int(unpushed)}
    cat_stats = {}
    for f in features:
        c = cat_stats.setdefault(f["category"], {"done": 0, "partial": 0, "todo": 0, "total": 0})
        c[f["status"]] += 1
        c["total"] += 1

    data = {
        "generated": dt.datetime.now().strftime("%Y-%m-%d %H:%M"),
        "stats": stats, "sync": sync, "features": features,
        "catStats": cat_stats, "repos": repo_data,
        "commits": commits[:14], "dateCounts": date_counts,
        "shots": {"entity": b64_thumb(SHOT1), "wire": b64_thumb(SHOT2)},
        "phase": {
            "engineCommits": len(commits),
            "dec12": date_counts.get("2026-12-12", 0),
        },
    }

    template = (ROOT / "scripts" / "workbench-template.html").read_text()
    html = template.replace("__DATA__", json.dumps(data, ensure_ascii=False))
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text(html)
    print(f"wrote {OUT} ({OUT.stat().st_size} bytes)")


if __name__ == "__main__":
    main()
