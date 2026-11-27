#!/usr/bin/env bash
set -euo pipefail
command -v redis-cli >/dev/null || { echo 'redis-cli required'; exit 2; }
for p in 6379 6380 6381; do redis-cli -p "$p" PING >/dev/null; done
redis-cli -p 6379 SET integration:key test-value | grep -q OK
v=$(redis-cli -p 6381 GET integration:key)
test "$v" = test-value
echo 'routing/write/read integration passed'
