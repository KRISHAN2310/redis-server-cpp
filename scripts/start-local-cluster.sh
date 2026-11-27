#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
mkdir -p run/node1 run/node2 run/node3
NODES='node1@127.0.0.1:6379,node2@127.0.0.1:6380,node3@127.0.0.1:6381'
for i in 1 2 3; do
  port=$((6378+i))
  KV_NODE_ID="node$i" KV_NODES="$NODES" KV_REPLICATION_FACTOR=2 KV_VNODES=128 KV_DATA_DIR="$ROOT/run/node$i" \
    nohup "$ROOT/build/redis-server" "$port" >"$ROOT/run/node$i/server.log" 2>&1 &
  echo $! >"$ROOT/run/node$i/server.pid"
done
sleep 1
printf 'Local cluster started on ports 6379, 6380, 6381. Stop with ./scripts/stop-local-cluster.sh\n'
