#!/usr/bin/env bash
# Repo tooling tests: config, asset diff/cache, shaders, generators, budgets,
# licenses, conventions. Exit 0 = PASS.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

# --- config schema ---------------------------------------------------------
"$ROOT/scripts/validate-config.py" "$ROOT/samples/demo/application/engine-config.json" >/dev/null
echo "PASS: engine config schema"

python3 - "$TMP/bad.json" <<'PY'
import json, sys
json.dump({"window": {"Title": "x", "Width": 0, "Height": 10, "V-sync": "yes",
                      "GPU-sync": False, "API": 9, "Full-screen": 2}}, open(sys.argv[1], "w"))
PY
if "$ROOT/scripts/validate-config.py" "$TMP/bad.json" >/dev/null 2>&1; then
  echo "FAIL: invalid config accepted"; exit 1
fi
echo "PASS: invalid config rejected"

# --- asset diff ------------------------------------------------------------
"$ROOT/scripts/asset-diff.py" "$ROOT/engine/asset" "$ROOT/engine/asset" >"$TMP/same.json"
python3 - "$TMP/same.json" <<'PY'
import json, sys
assert json.load(open(sys.argv[1]))["identical"] is True
PY
echo "PASS: identical asset dirs"

mkdir -p "$TMP/a" "$TMP/b"
printf one >"$TMP/a/x.txt"; printf one >"$TMP/b/x.txt"
printf two >"$TMP/a/y.txt"; printf three >"$TMP/b/y.txt"
if "$ROOT/scripts/asset-diff.py" "$TMP/a" "$TMP/b" --fail-on-diff >"$TMP/diff.json"; then
  echo "FAIL: changed assets not detected"; exit 1
fi
python3 - "$TMP/diff.json" <<'PY'
import json, sys
r = json.load(open(sys.argv[1]))
assert r["identical"] is False and len(r["changed"]) == 1, r
PY
echo "PASS: asset diff detects changes"

# --- asset cache -----------------------------------------------------------
mkdir -p "$TMP/cache"
printf a >"$TMP/cache/one.txt"; printf b >"$TMP/cache/two.txt"
"$ROOT/scripts/asset-cache.py" "$TMP/cache" >"$TMP/cache1.json"
"$ROOT/scripts/asset-cache.py" "$TMP/cache" >"$TMP/cache2.json"
python3 - "$TMP/cache1.json" "$TMP/cache2.json" <<'PY'
import json, sys
a, b = json.load(open(sys.argv[1])), json.load(open(sys.argv[2]))
assert a["misses"] == 2 and b["hits"] == 2, (a, b)
PY
printf c >"$TMP/cache/one.txt"
"$ROOT/scripts/asset-cache.py" "$TMP/cache" >"$TMP/cache3.json"
python3 - "$TMP/cache3.json" <<'PY'
import json, sys
assert json.load(open(sys.argv[1]))["updated"] == 1
PY
echo "PASS: asset cache hit/miss/update"

# --- shader include validation --------------------------------------------
mkdir -p "$TMP/shaders"
echo 'float x;' >"$TMP/shaders/ok.h"
printf '#include "ok.h"\n' >"$TMP/shaders/main.frag"
"$ROOT/scripts/validate-shaders.py" "$TMP/shaders" >/dev/null || { echo "FAIL: clean shader rejected"; exit 1; }
printf '#include "missing.h"\n' >"$TMP/shaders/bad.frag"
if "$ROOT/scripts/validate-shaders.py" "$TMP/shaders" >/dev/null 2>&1; then
  echo "FAIL: missing include accepted"; exit 1
fi
rm -f "$TMP/shaders/bad.frag"
printf '#include "b.h"\n' >"$TMP/shaders/a.h"
printf '#include "a.h"\n' >"$TMP/shaders/b.h"
printf '#include "a.h"\n' >"$TMP/shaders/cyc.frag"
if "$ROOT/scripts/validate-shaders.py" "$TMP/shaders" >/dev/null 2>&1; then
  echo "FAIL: include cycle accepted"; exit 1
fi
echo "PASS: shader include validation"

# --- procedural texture ----------------------------------------------------
"$ROOT/scripts/proc-texture.py" "$TMP/t1.png" --size 32 --seed 5 >/dev/null
"$ROOT/scripts/proc-texture.py" "$TMP/t2.png" --size 32 --seed 5 >/dev/null
"$ROOT/scripts/proc-texture.py" "$TMP/t3.png" --size 32 --seed 6 >/dev/null
H1=$(sha256sum "$TMP/t1.png" | cut -d' ' -f1)
H2=$(sha256sum "$TMP/t2.png" | cut -d' ' -f1)
H3=$(sha256sum "$TMP/t3.png" | cut -d' ' -f1)
[ "$H1" = "$H2" ] || { echo "FAIL: same seed texture differs"; exit 1; }
[ "$H1" != "$H3" ] || { echo "FAIL: different seed texture identical"; exit 1; }
[ -s "$TMP/t1.png" ] || { echo "FAIL: texture empty"; exit 1; }
echo "PASS: procedural texture determinism"

# --- procedural mesh -------------------------------------------------------
"$ROOT/scripts/proc-mesh.py" "$TMP/m1.obj" --shape cube --size 2 >/dev/null
"$ROOT/scripts/proc-mesh.py" "$TMP/m2.obj" --shape cube --size 2 >/dev/null
"$ROOT/scripts/proc-mesh.py" "$TMP/m3.obj" --shape sphere --size 2 --segments 8 --rings 4 >/dev/null
M1=$(sha256sum "$TMP/m1.obj" | cut -d' ' -f1)
M2=$(sha256sum "$TMP/m2.obj" | cut -d' ' -f1)
M3=$(sha256sum "$TMP/m3.obj" | cut -d' ' -f1)
[ "$M1" = "$M2" ] || { echo "FAIL: same cube args differ"; exit 1; }
[ "$M1" != "$M3" ] || { echo "FAIL: sphere and cube identical"; exit 1; }
python3 - "$TMP/m3.obj" <<'PY'
import math, sys
norms = []
for line in open(sys.argv[1]):
    if line.startswith("vn "):
        norms.append([float(x) for x in line.split()[1:]])
assert norms, "no normals"
assert all(abs(math.sqrt(sum(v*v for v in n)) - 1.0) < 1e-3 for n in norms), "non-unit normals"
PY
"$ROOT/scripts/proc-mesh.py" "$TMP/l1.obj" --shape lsystem --size 2 --iterations 2 >/dev/null
"$ROOT/scripts/proc-mesh.py" "$TMP/l2.obj" --shape lsystem --size 2 --iterations 2 >/dev/null
"$ROOT/scripts/proc-mesh.py" "$TMP/l3.obj" --shape lsystem --size 2 --iterations 3 >/dev/null
L1=$(sha256sum "$TMP/l1.obj" | cut -d' ' -f1); L2=$(sha256sum "$TMP/l2.obj" | cut -d' ' -f1); L3=$(sha256sum "$TMP/l3.obj" | cut -d' ' -f1)
[ "$L1" = "$L2" ] || { echo "FAIL: same L-system args differ"; exit 1; }
[ "$L1" != "$L3" ] || { echo "FAIL: L-system iterations ignored"; exit 1; }
echo "PASS: L-system mesh determinism"
echo "PASS: procedural mesh determinism and normals"

# --- render graph ----------------------------------------------------------
cat >"$TMP/rg_ok.json" <<'JSON'
{"passes":[{"name":"shadow","reads":[],"writes":["shadowMap"]},{"name":"shading","reads":["shadowMap"],"writes":["color"]}]}
JSON
"$ROOT/scripts/validate-render-graph.py" "$TMP/rg_ok.json" >/dev/null || { echo "FAIL: valid render graph rejected"; exit 1; }
cat >"$TMP/rg_bad.json" <<'JSON'
{"passes":[{"name":"shading","reads":["shadowMap"],"writes":["color"]},{"name":"post","reads":["color"],"writes":["color"]}]}
JSON
if "$ROOT/scripts/validate-render-graph.py" "$TMP/rg_bad.json" >/dev/null 2>&1; then
  echo "FAIL: invalid render graph accepted"; exit 1
fi
echo "PASS: render graph validation"

# --- asset database -------------------------------------------------------
mkdir -p "$TMP/db"
printf 'mtllib mat.mtl\nv 0 0 0\n' >"$TMP/db/model.obj"
printf 'newmtl m\nmap_Kd tex.png\n' >"$TMP/db/mat.mtl"
printf 'png' >"$TMP/db/tex.png"
"$ROOT/scripts/asset-db.py" build "$TMP/db" --manifest "$TMP/db/db.json" >/dev/null
python3 - "$TMP/db/db.json" <<'PY'
import json, sys
d = json.load(open(sys.argv[1]))
by_path = {a["path"]: a for a in d["assets"]}
assert len(d["assets"]) == 3 and not d["unresolved"], d
assert by_path["model.obj"]["deps"] == [by_path["mat.mtl"]["guid"]]
assert by_path["mat.mtl"]["deps"] == [by_path["tex.png"]["guid"]]
PY
MTL_GUID=$(python3 -c "import json;d=json.load(open('$TMP/db/db.json'));print(next(a['guid'] for a in d['assets'] if a['path']=='mat.mtl'))")
mv "$TMP/db/mat.mtl" "$TMP/db/material.mtl"
printf 'mtllib material.mtl\nv 0 0 0\n' >"$TMP/db/model.obj"
"$ROOT/scripts/asset-db.py" build "$TMP/db" --manifest "$TMP/db/db2.json" >/dev/null
"$ROOT/scripts/asset-db.py" find "$MTL_GUID" --manifest "$TMP/db/db2.json" | grep -q 'material.mtl' \
  || { echo "FAIL: renamed asset lost its GUID"; exit 1; }
echo "PASS: asset database GUID/deps survive rename"

# --- import CLI -----------------------------------------------------------
"$ROOT/scripts/import-asset.py" asset/scene/MaleHuman.obj >"$TMP/import.json"
python3 - "$TMP/import.json" <<'PY'
import json, sys
r = json.load(open(sys.argv[1]))
assert r["ok"] is True and r["meshes"] > 0, r
PY
if "$ROOT/scripts/import-asset.py" asset/scene/missing.obj >/dev/null 2>&1; then
  echo "FAIL: missing asset import succeeded"; exit 1
fi
echo "PASS: headless import CLI"

# --- budget report ---------------------------------------------------------
"$ROOT/scripts/budget-report.py" --json --no-load >"$TMP/budget.json"
python3 - "$TMP/budget.json" <<'PY'
import json, sys
r = json.load(open(sys.argv[1]))
assert r["binary"]["bytes"] > 0
assert r["asset_total"]["count"] > 100
assert len(r["asset_groups"]) >= 5
PY
echo "PASS: budget report"

# --- license report --------------------------------------------------------
"$ROOT/scripts/license-report.py" --json >"$TMP/licenses.json"
python3 - "$TMP/licenses.json" <<'PY'
import json, sys
r = json.load(open(sys.argv[1]))
assert len(r["dependencies"]) == 17
assert len([d for d in r["dependencies"] if d["status"] == "found"]) >= 10
PY
echo "PASS: license report"

# --- conventions -----------------------------------------------------------
"$ROOT/scripts/convention-check.sh" >/dev/null
echo "PASS: conventions"
echo "TOOLING: PASS"
