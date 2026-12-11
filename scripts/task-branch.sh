#!/usr/bin/env bash
# Create a task branch after validating the task id exists in tasks.md (AF-098).
# Usage: scripts/task-branch.sh T-042 entity-spawn [--dry-run]
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TASK="${1:?usage: task-branch.sh <T-xxx> <slug> [--dry-run]}"
SLUG="${2:?usage: task-branch.sh <T-xxx> <slug> [--dry-run]}"
DRY="${3:-}"
TASKS="$ROOT/specs/001-deterministic-agent-loop/tasks.md"

if ! grep -qE "^- \[[ x]\] \*\*${TASK}\*\*" "$TASKS"; then
  echo "ERROR: $TASK is not in tasks.md" >&2
  exit 1
fi
BRANCH="task/${TASK}-${SLUG}"
if [ "$DRY" = "--dry-run" ]; then
  echo "$BRANCH"
  exit 0
fi
cd "$ROOT"
git checkout -b "$BRANCH"
