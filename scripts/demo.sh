#!/usr/bin/env bash
set -euo pipefail
for p in 6379 6380 6381; do redis-cli -p "$p" PING; done
redis-cli -p 6379 SET demo:welcome 'distributed hello'
redis-cli -p 6381 GET demo:welcome
redis-cli -p 6379 INFO
