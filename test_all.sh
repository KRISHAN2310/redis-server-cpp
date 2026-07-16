#!/usr/bin/env bash

# ============================================================
# Redis Clone Test Suite
# Author: Krishan Gopal
# ============================================================

PORT=6379

echo "=========================================="
echo "      Redis Clone Test Suite v1.0"
echo "=========================================="
echo

# Check if server is running
if ! redis-cli -p $PORT PING >/dev/null 2>&1; then
    echo "❌ Redis server is not running on port $PORT"
    echo
    echo "Start your server first:"
    echo "./my_redis_server"
    exit 1
fi

echo "✅ Server is running."
echo

#############################################
echo "========== COMMON COMMANDS ==============="
#############################################

redis-cli -p $PORT FLUSHALL

echo
echo "PING"
redis-cli -p $PORT PING

echo
echo "ECHO"
redis-cli -p $PORT ECHO "Hello Redis Clone"

echo
echo "FLUSHALL"
redis-cli -p $PORT FLUSHALL

#############################################
echo
echo "======= STRING OPERATIONS ================"
#############################################

echo
echo "SET"
redis-cli -p $PORT SET mykey myvalue

echo
echo "GET"
redis-cli -p $PORT GET mykey

echo
echo "KEYS"
redis-cli -p $PORT KEYS '*'

echo
echo "TYPE"
redis-cli -p $PORT TYPE mykey

echo
echo "DEL"
redis-cli -p $PORT DEL mykey

echo
echo "GET after DEL"
redis-cli -p $PORT GET mykey

#############################################
echo
echo "========= EXPIRE TEST ===================="
#############################################

redis-cli -p $PORT SET session1 temporary

redis-cli -p $PORT EXPIRE session1 2

echo
echo "Waiting 3 seconds..."

sleep 3

echo
echo "GET session1"
redis-cli -p $PORT GET session1

#############################################
echo
echo "=========== RENAME TEST =================="
#############################################

redis-cli -p $PORT SET oldkey hello

redis-cli -p $PORT RENAME oldkey newkey

redis-cli -p $PORT GET newkey

#############################################
echo
echo "=========== LIST TESTS ==================="
#############################################

redis-cli -p $PORT DEL mylist

echo
echo "RPUSH"
redis-cli -p $PORT RPUSH mylist a b c

echo
echo "LGET"
redis-cli -p $PORT LGET mylist

echo
echo "LLEN"
redis-cli -p $PORT LLEN mylist

echo
echo "LPUSH"
redis-cli -p $PORT LPUSH mylist start

echo
echo "RPUSH"
redis-cli -p $PORT RPUSH mylist end

echo
echo "LPOP"
redis-cli -p $PORT LPOP mylist

echo
echo "RPOP"
redis-cli -p $PORT RPOP mylist

echo
echo "LREM"
redis-cli -p $PORT RPUSH mylist x y x z x
redis-cli -p $PORT LREM mylist 2 x

echo
echo "LINDEX"
redis-cli -p $PORT LINDEX mylist 1

echo
echo "LSET"
redis-cli -p $PORT LSET mylist 1 new_value

echo
echo "LGET"
redis-cli -p $PORT LGET mylist

#############################################
echo
echo "=========== HASH TESTS ==================="
#############################################

redis-cli -p $PORT DEL user:1

echo
echo "HSET"
redis-cli -p $PORT HSET user:1 name Alice age 30 email alice@example.com

echo
echo "HGET"
redis-cli -p $PORT HGET user:1 email

echo
echo "HEXISTS"
redis-cli -p $PORT HEXISTS user:1 name

echo
echo "HEXISTS (missing)"
redis-cli -p $PORT HEXISTS user:1 address

echo
echo "HLEN"
redis-cli -p $PORT HLEN user:1

echo
echo "HKEYS"
redis-cli -p $PORT HKEYS user:1

echo
echo "HVALS"
redis-cli -p $PORT HVALS user:1

echo
echo "HGETALL"
redis-cli -p $PORT HGETALL user:1

echo
echo "HDEL"
redis-cli -p $PORT HDEL user:1 age

echo
echo "HGETALL"
redis-cli -p $PORT HGETALL user:1

echo
echo "HMSET"
redis-cli -p $PORT HMSET user:2 name Bob age 25 city Paris

echo
echo "HGETALL"
redis-cli -p $PORT HGETALL user:2

#############################################
echo
echo "=========== CLEANUP ======================"
#############################################

redis-cli -p $PORT FLUSHALL

echo
echo "=========================================="
echo "   ✅ All Redis Clone Tests Completed"
echo "=========================================="