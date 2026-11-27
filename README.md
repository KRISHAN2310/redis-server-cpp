# Redis-Compatible Distributed Key-Value Store

A distributed, Redis-compatible key-value storage engine built from scratch in **C++17** using TCP sockets, multithreading, consistent hashing, write-ahead logging, snapshots, and primary-replica replication.

The project extends a single-node Redis-like server into a configurable three-node distributed system, demonstrating core concepts in systems programming, networking, persistence, and distributed systems.

> **Project status:** Working educational distributed KV prototype. It supports a subset of Redis commands and RESP communication. It is not a drop-in replacement for Redis or a production consensus-based database.

## Architecture

![System Architecture](system_architecture.png)

### Request flow

1. A client connects to any available cluster node using the Redis Serialization Protocol (RESP).
2. The receiving node calculates the key's owner using an FNV-1a consistent-hashing ring.
3. Requests are forwarded to the deterministic primary node when necessary.
4. The primary persists mutations to its write-ahead log (WAL) and synchronizes the log to disk.
5. The primary applies the mutation locally and synchronously sends the corresponding operation to configured replicas.
6. Nodes exchange heartbeat messages and periodically perform best-effort anti-entropy to repair missing current values.

## Key Features

### 1. Redis-Compatible TCP Server
- C++17 implementation using POSIX TCP sockets.
- RESP-based client communication.
- Compatible with `redis-cli` for supported commands.
- Concurrent client connections using threads.
- Core key-value operations: `SET`, `GET`, `DEL`, `EXISTS`.
- TTL management using `EXPIRE` and `TTL`.
- Additional legacy commands for lists, hashes, key inspection, and database operations.

### 2. Distributed Cluster
- Three independently running server processes.
- Configurable static cluster membership.
- Consistent hashing using an FNV-1a hash function.
- Configurable virtual nodes per physical node.
- Deterministic primary ownership for keys.
- Request forwarding to the appropriate primary.
- Configurable replication factor.

### 3. Replication and Recovery
- Primary-to-replica synchronous apply operations.
- Internal replication requests.
- Periodic heartbeat-based node availability monitoring.
- Best-effort anti-entropy for recovering missing current values.
- Node restart and replica rejoin support.

### 4. Persistence
- Append-only write-ahead log.
- Hex-encoded key/value records.
- `fdatasync` after WAL appends.
- Periodic snapshots and snapshots during orderly shutdown.
- Atomic snapshot replacement using temporary files and rename.
- Startup recovery through snapshot loading and WAL replay.

### 5. Testing and Benchmarking
- Automated three-node integration test.
- Replica failure and rejoin test.
- Concurrent client testing.
- Persistence and restart-recovery checks.
- Python-based TCP benchmark client.
- Throughput and latency measurements.

## Technology Stack

| Category | Technologies |
|---|---|
| Language | C++17 |
| Networking | POSIX TCP Sockets |
| Concurrency | C++ Threads, Mutexes |
| Distributed Systems | Consistent Hashing, Replication, Heartbeats |
| Persistence | Write-Ahead Logging, Snapshots |
| Protocol | Redis Serialization Protocol (RESP) |
| Build System | CMake |
| Testing | CTest, Python |
| Benchmarking | Python |
| Deployment | Linux, Docker, Docker Compose |

## Project Structure

```text
redis-server-cpp/
│
├── include/
│   ├── RedisCommandHandler.h
│   ├── RedisDatabase.h
│   └── RedisServer.h
│
├── src/
│   ├── main.cpp
│   ├── RedisServer.cpp
│   ├── RedisDatabase.cpp
│   ├── RedisCommandHandler.cpp
│   ├── cluster.cpp
│   └── cluster.hpp
│
├── tests/
│   ├── smoke.py
│   ├── rejoin.py
│   └── integration.sh
│
├── scripts/
│   ├── benchmark.py
│   ├── demo.sh
│   ├── start-local-cluster.sh
│   ├── stop-local-cluster.sh
│   └── start-cluster.sh
│
├── system_architecture.png
├── BENCHMARK_RESULTS.md
├── CMakeLists.txt
├── Dockerfile
├── docker-compose.yml
├── Makefile
└── README.md
```

## Getting Started

### Prerequisites

- Linux or WSL2 with Ubuntu.
- C++17-compatible compiler.
- CMake 3.16 or later.
- Python 3.
- POSIX threads.
- `redis-cli` for interactive testing.

On Ubuntu:

```bash
sudo apt update

sudo apt install -y \
    build-essential \
    cmake \
    git \
    python3 \
    redis-tools
```

### 1. Clone the repository

```bash
git clone https://github.com/KRISHAN2310/redis-server-cpp.git

cd redis-server-cpp
```

### 2. Build the project

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

cmake --build build -j"$(nproc)"
```

The compiled executable will be available at:

```text
build/redis-server
```

### 3. Run automated tests

```bash
ctest --test-dir build --output-on-failure
```

The project includes two integration tests:

| Test | Purpose |
|---|---|
| `three_node_smoke` | Tests three-node operation, request routing, replication, TTL, concurrent clients, snapshots, and restart recovery. |
| `replica_rejoin` | Tests replica unavailability, restart, anti-entropy recovery, and data accessibility. |

## Running the Three-Node Cluster

The local cluster script builds the project and launches three independent server processes.

Make the scripts executable:

```bash
chmod +x scripts/*.sh
```

Start the cluster:

```bash
./scripts/start-local-cluster.sh
```

The cluster uses these default ports:

| Node | Node ID | Port |
|---|---|---:|
| Node 1 | node1 | 6379 |
| Node 2 | node2 | 6380 |
| Node 3 | node3 | 6381 |

Each node maintains its own runtime directory:

```text
run/
├── node1/
├── node2/
└── node3/
```

Stop the local cluster:

```bash
./scripts/stop-local-cluster.sh
```

### Docker Compose (Alternative)

The repository also provides a Docker Compose configuration:

```bash
docker compose up --build -d
```

Stop the containers:

```bash
docker compose down
```

Docker deployment requires Docker Engine and the Docker Compose plugin.

## Configuration

Each node reads its configuration through environment variables.

| Variable | Default | Description |
|---|---|---|
| `KV_NODE_ID` | `node1` | Unique node identifier |
| `KV_NODES` | Local-only node | Static cluster membership |
| `KV_REPLICATION_FACTOR` | `2` | Configured replication factor |
| `KV_VNODES` | `128` | Virtual nodes per physical node |
| `KV_DATA_DIR` | `.` | Directory for WAL and snapshots |

Example of starting Node 1 manually:

```bash
KV_NODE_ID=node1 \
KV_NODES='node1@127.0.0.1:6379,node2@127.0.0.1:6380,node3@127.0.0.1:6381' \
KV_REPLICATION_FACTOR=2 \
KV_VNODES=128 \
KV_DATA_DIR=run/node1 \
./build/redis-server 6379
```

Use the same membership configuration on every node, changing the node ID, port, and data directory for each process.

## Supported Commands

### Distributed Key-Value Commands

| Command | Description |
|---|---|
| `PING` | Test server connectivity |
| `INFO` | Display node and cluster information |
| `SET key value` | Store a key-value pair |
| `GET key` | Retrieve a value |
| `DEL key` | Delete a key |
| `EXISTS key` | Check key existence |
| `EXPIRE key seconds` | Set key expiration |
| `TTL key` | Retrieve remaining key lifetime |

The original single-node command handler also contains additional operations for lists, hashes, key inspection, renaming, and database management.

**Important:** Those legacy operations remain node-local in cluster mode. They are not distributed or replicated. `SET` currently accepts one value token and does not implement Redis options such as `NX`, `XX`, `EX`, or `PX`.

### Example: Cross-Node Communication

Write a key through Node 1:

```bash
redis-cli -p 6379 SET customer:42 Krishan
```

Read it through Node 2:

```bash
redis-cli -p 6380 GET customer:42
```

Read it through Node 3:

```bash
redis-cli -p 6381 GET customer:42
```

Inspect cluster information:

```bash
redis-cli -p 6379 INFO
```

## Persistence and Recovery

The distributed storage path uses two persistence mechanisms:

**Write-Ahead Logging (WAL)**
- Mutations are appended to an on-disk log.
- Key and value fields are hex-encoded.
- Each append is followed by `fdatasync`.
- WAL records are replayed during startup.

**Snapshots**
- Snapshots are generated periodically and during orderly shutdown.
- A temporary snapshot is synchronized before atomic replacement.
- The containing directory is synchronized after rename.
- Startup loads the snapshot and then replays the WAL.

The distributed WAL is not currently compacted or truncated, so disk usage grows over time.

The legacy single-node database uses a separate `dump.my_rdb` persistence path.

## Failure Detection and Recovery

The cluster includes basic node monitoring and recovery mechanisms.

- Heartbeats run periodically to identify unavailable peers.
- `INFO` exposes peer availability.
- A node can be stopped and restarted independently.
- Periodic best-effort anti-entropy attempts to recover missing current values from configured primaries.

The implementation does not provide automatic primary promotion or consensus-based failover.

If a primary becomes unavailable, requests for keys owned by that primary can fail until it becomes available again.

## Benchmarking

Run the included Python benchmark:

```bash
python3 scripts/benchmark.py \
    --port 6379 \
    --requests 2000 \
    --clients 4
```

The benchmark uses persistent TCP connections and measures sequential SET/GET pairs from concurrent clients.

### Recorded Benchmark Results

The following results are documented in `BENCHMARK_RESULTS.md`.

Environment: Linux x86_64, 3 visible CPUs, 5.8 GiB RAM, Release build.

Workload: 4 concurrent clients, 2,000 SET/GET pairs per client.

| Metric | Single Node | Three-Node Cluster |
|---|---:|---:|
| Operations | 4,000 | 4,000 |
| Throughput | 4,695.1 ops/sec | 4,452.5 ops/sec |
| Average pair latency | 1.649 ms | 1.775 ms |
| P50 pair latency | 1.331 ms | 1.642 ms |
| P95 pair latency | 3.661 ms | 2.842 ms |
| P99 pair latency | 6.059 ms | 4.325 ms |
| Worker errors | 0 | 0 |

These are short, environment-specific measurements, not performance guarantees. The workload is closed-loop and does not test pipelining, open-loop saturation, mixed payload sizes, or long-duration stability.

See [BENCHMARK_RESULTS.md](BENCHMARK_RESULTS.md) for the full methodology and raw measurements.

## Design Limitations

This project intentionally exposes several distributed-systems challenges rather than hiding them.

| Area | Current limitation |
|---|---|
| Consensus | No Raft or Paxos |
| Failover | No automatic primary promotion |
| Consistency | No formal linearizability guarantee |
| Replication | Synchronous primary-to-replica apply, not consensus commit |
| Recovery | Anti-entropy repairs current values, not complete history |
| Deletes | Delete tombstones are not transferred during anti-entropy |
| Membership | Static membership; no automatic partition migration |
| WAL | No compaction or segment rotation |
| Security | No authenticated or encrypted node-to-node communication |
| Concurrency | Thread-per-connection model, not a bounded worker pool |
| Redis compatibility | Only a subset of commands and protocol behavior |

A successful replicated write means configured replica RPCs returned recognized success responses. It does not mean the operation has been committed through a consensus protocol.

## Future Improvements

- Implement bounded worker-thread pools.
- Strengthen RESP parsing and malformed-request handling.
- Add WAL compaction and log rotation.
- Introduce versioned replication and delete tombstones.
- Improve concurrent repair/write ordering.
- Explore quorum-based operations and consensus protocols.
- Add sanitizer and fuzz testing.
- Add continuous integration with GitHub Actions.
- Improve observability with metrics and structured logging.

## Learning Outcomes

Building this project involved practical work with:

- Low-level TCP socket programming.
- C++ concurrency and synchronization.
- Redis Serialization Protocol.
- Consistent hashing and virtual nodes.
- Primary-replica replication.
- Write-ahead logging and snapshot recovery.
- Failure detection and replica rejoining.
- Integration testing and performance measurement.

## Author

**Krishan Gopal**



GitHub: [KRISHAN2310](https://github.com/KRISHAN2310)

---

*Built as a hands-on systems programming and distributed systems project using C++17.*