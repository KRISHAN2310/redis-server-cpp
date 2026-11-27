#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
docker compose up --build -d
printf '3-node cluster starting. Ports: 6379, 6380, 6381\n'
