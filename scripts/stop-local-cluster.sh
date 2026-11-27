#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
for i in 1 2 3; do
  f="$ROOT/run/node$i/server.pid"
  if [[ -f "$f" ]]; then kill -TERM "$(cat "$f")" 2>/dev/null || true; rm -f "$f"; fi
done
