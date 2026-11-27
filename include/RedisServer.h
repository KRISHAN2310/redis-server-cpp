#ifndef REDIS_SERVER_H
#define REDIS_SERVER_H

#include <string>
#include <atomic>

class RedisServer {
public:
    RedisServer(int port, const std::string& dumpPath = "dump.my_rdb");
    void run();
    void shutdown();

private:
    int port;
    std::string dump_path;
    int server_socket;
    std::atomic<bool> running;

    // Setup signal handling for graceful shutdown (ctrl + c) 
    void setupSignalHandler();
};

#endif