# 🚀 Redis Clone in Modern C++

A multithreaded Redis-inspired in-memory database server built from scratch in **Modern C++ (C++17)** using **TCP sockets**, **RESP (Redis Serialization Protocol)**, and **thread-safe in-memory data structures**.

This project demonstrates practical concepts in **systems programming**, **network programming**, **multithreading**, and **backend development** by implementing a subset of Redis functionality from scratch.

---

## ✨ Features

- ✅ TCP Socket Server
- ✅ RESP Protocol Parsing
- ✅ Multi-client Concurrent Connections
- ✅ Thread-safe In-Memory Database
- ✅ String, List and Hash Data Types
- ✅ Key Expiration (TTL)
- ✅ Automatic Database Persistence
- ✅ Graceful Shutdown (Ctrl + C)
- ✅ Compatible with `redis-cli`
- ✅ Built using Modern C++17

---

## 🛠 Tech Stack

| Category | Technology |
|----------|------------|
| Language | C++17 |
| Networking | POSIX TCP Sockets |
| Concurrency | std::thread |
| Synchronization | std::mutex |
| Data Structures | std::unordered_map, std::vector |
| Protocol | RESP |
| Persistence | File I/O |
| Build System | GNU Make |

---

# 🏗 System Architecture

```text
                 +----------------------+
                 |      redis-cli       |
                 +----------+-----------+
                            |
                            | TCP
                            |
                 +----------v-----------+
                 |     RedisServer      |
                 +----------+-----------+
                            |
                            |
                 +----------v-----------+
                 | RedisCommandHandler  |
                 +----------+-----------+
                            |
                            |
                 +----------v-----------+
                 |    RedisDatabase     |
                 +----------+-----------+
                            |
        +-------------------+-------------------+
        |                   |                   |
        v                   v                   v
   String Store        List Store         Hash Store
                            |
                            |
                            v
                  Persistence (dump.my_rdb)
```

---

# 📂 Project Structure

```text
redis-clone-cpp/
│
├── include/
│   ├── RedisServer.h
│   ├── RedisDatabase.h
│   └── RedisCommandHandler.h
│
├── src/
│   ├── main.cpp
│   ├── RedisServer.cpp
│   ├── RedisDatabase.cpp
│   └── RedisCommandHandler.cpp
│
├── Concepts,UseCases&Tests.md
├── test_all.sh
├── Makefile
├── README.md
├── .gitignore
└── .gitattributes
```

---

# 🚀 Supported Commands

## Common Commands

- PING
- ECHO
- FLUSHALL

---

## String Operations

- SET
- GET
- DEL
- KEYS
- TYPE
- EXPIRE
- RENAME

---

## List Operations

- LPUSH
- RPUSH
- LPOP
- RPOP
- LLEN
- LGET
- LREM
- LINDEX
- LSET

---

## Hash Operations

- HSET
- HGET
- HEXISTS
- HDEL
- HKEYS
- HVALS
- HLEN
- HGETALL
- HMSET

---

# ⚙️ Build Instructions

### Clone Repository

```bash
git clone https://github.com/KRISHAN2310/redis-server-cpp.git

cd redis-clone-cpp
```

### Build

```bash
make
```

### Clean Build Files

```bash
make clean
```

---

# ▶️ Run the Server

Default Port (6379)

```bash
./my_redis_server
```

Custom Port

```bash
./my_redis_server 6380
```

---

# 💻 Connect Using redis-cli

```bash
redis-cli -p 6379
```

Example Session

```text
127.0.0.1:6379> PING
PONG

127.0.0.1:6379> SET name Krish
OK

127.0.0.1:6379> GET name
"Krish"

127.0.0.1:6379> LPUSH fruits Apple Banana Mango
(integer) 3

127.0.0.1:6379> LGET fruits
1) "Mango"
2) "Banana"
3) "Apple"

127.0.0.1:6379> HSET user name Alice age 21
(integer) 2

127.0.0.1:6379> HGETALL user
1) "name"
2) "Alice"
3) "age"
4) "21"
```

---

# 💾 Persistence

The database is automatically:

- Saved every **5 minutes**
- Saved during graceful shutdown (`Ctrl + C`)
- Loaded automatically during startup

Persistence file:

```text
dump.my_rdb
```

---

# 🔒 Thread Safety

Each client connection is handled in a separate thread using `std::thread`.

Database operations are synchronized using `std::mutex` to ensure safe concurrent access and prevent race conditions.

---

# 📊 Time Complexity

| Operation | Average Complexity |
|-----------|-------------------:|
| SET | O(1) |
| GET | O(1) |
| DEL | O(1) |
| KEYS | O(n) |
| HSET | O(1) |
| HGET | O(1) |
| LPUSH | O(1) |
| RPUSH | O(1) (Amortized) |
| LLEN | O(1) |

---

# 🧠 Concepts Demonstrated

- Socket Programming
- TCP/IP Networking
- Redis Serialization Protocol (RESP)
- Concurrent Programming
- Thread Synchronization
- In-Memory Database Design
- Singleton Pattern
- Hash Tables
- File Persistence
- Command Parsing
- Backend System Design

---

# 🧪 Testing

Run the automated test script:

```bash
chmod +x test_all.sh

./test_all.sh
```

Or connect manually using:

```bash
redis-cli -p 6379
```

For additional command examples and implementation details, see:

```text
Concepts,UseCases&Tests.md
```

---

# 📌 Future Improvements

- Thread Pool
- epoll-based Event Loop
- Binary RDB Persistence
- Append Only File (AOF)
- Transactions (MULTI / EXEC)
- Pub/Sub Messaging
- Authentication
- Replication
- Configuration File
- Docker Support
- Unit Tests
- GitHub Actions CI/CD

---

# 📚 Learning Outcomes

This project helped strengthen my understanding of:

- Modern C++
- Socket Programming
- Operating Systems
- Concurrent Programming
- Backend Engineering
- In-Memory Database Design
- Redis Internals

---

# 👨‍💻 Author

**Krishan Gopal**


---

## ⭐ If you found this project useful, consider giving it a star!