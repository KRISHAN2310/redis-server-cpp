#include "../include/RedisServer.h"
#include "../include/RedisDatabase.h"
#include <iostream>
#include <cstdlib>
#include <filesystem>
int main(int argc,char**argv){int port=argc>1?std::stoi(argv[1]):(getenv("KV_PORT")?std::stoi(getenv("KV_PORT")):6379);std::string dir=getenv("KV_DATA_DIR")?getenv("KV_DATA_DIR"):".";std::filesystem::create_directories(dir);if(RedisDatabase::getInstance().load(dir+"/dump.my_rdb"))std::cout<<"Legacy database loaded\n";RedisServer server(port,dir+"/dump.my_rdb");server.run();return 0;}
