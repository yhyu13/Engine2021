#!/usr/bin/env bash
# Repository convention checks for agents (AF-099).
set -uo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
fail=0
violations=0

ok()   { echo "PASS  $1"; }
bad()  { echo "FAIL  $1"; fail=1; violations=$((violations+1)); }

required=(
  "AGENTS.md"
  "DOC/features/AGENT_API.md"
  "DOC/features/ERRORS.md"
  "DOC/features/STATUS.md"
  "DOC/linux/PORTING.md"
  "specs/001-deterministic-agent-loop/tasks.md"
  "scripts/build-linux.sh"
  "scripts/test-linux.sh"
  "scripts/test-agent-all.sh"
)
for f in "${required[@]}"; do
  if [ -e "$ROOT/$f" ]; then ok "file $f"; else bad "missing $f"; fi
done

# Scripts must have a shebang and be executable.
for f in "$ROOT"/scripts/*.sh; do
  name="scripts/$(basename "$f")"
  if [ ! -x "$f" ]; then bad "$name is not executable"; continue; fi
  if ! head -1 "$f" | grep -q '^#!'; then bad "$name has no shebang"; continue; fi
  ok "script $name"
done

# AGENTS.md must document the Linux entry points.
if grep -q "scripts/build-linux.sh" "$ROOT/AGENTS.md" && grep -q "test-agent-all.sh" "$ROOT/AGENTS.md"; then
  ok "AGENTS.md documents build/test entry points"
else
  bad "AGENTS.md is missing build/test entry points"
fi

# API docs should cover the live tool surface (count table rows).
tool_rows=$(grep -c '^| `[a-z].*` |' "$ROOT/DOC/features/AGENT_API.md" || true)
if [ "$tool_rows" -ge 40 ]; then
  ok "API docs list $tool_rows tools"
else
  bad "API docs list only $tool_rows tool rows"
fi

# Task file should stay dependency-ordered and sizeable.
task_count=$(grep -cE '^\- \[[ x]\] \*\*T-[0-9]+' "$ROOT/specs/001-deterministic-agent-loop/tasks.md" || true)
if [ "$task_count" -ge 50 ]; then
  ok "task list has $task_count tasks"
else
  bad "task list has only $task_count tasks"
fi

if [ "$fail" -ne 0 ]; then
  echo "CONVENTIONS: FAIL ($violations violations)"
  exit 1
fi
echo "CONVENTIONS: PASS"
