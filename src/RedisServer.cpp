#include "../include/RedisServer.h"
#include "../include/RedisCommandHandler.h"
#include "../include/RedisDatabase.h"
#include <iostream>
#include <sys/socket.h>
#include <unistd.h>
#include <netinet/in.h>
#include <vector>
#include <thread>
#include <cstring>
#include <signal.h>
#include <mutex>
#include <algorithm>
#include <memory>
#include <atomic>
static RedisServer* globalServer=nullptr;
static void signalHandler(int){if(globalServer)globalServer->shutdown();}
void RedisServer::setupSignalHandler(){signal(SIGINT,signalHandler);signal(SIGTERM,signalHandler);}
RedisServer::RedisServer(int p,const std::string& dumpPath):port(p),dump_path(dumpPath),server_socket(-1),running(true){globalServer=this;setupSignalHandler();}
void RedisServer::shutdown(){running=false;if(server_socket!=-1){::shutdown(server_socket,SHUT_RDWR);close(server_socket);server_socket=-1;}}
void RedisServer::run(){server_socket=socket(AF_INET,SOCK_STREAM,0);if(server_socket<0){perror("socket");return;}int opt=1;setsockopt(server_socket,SOL_SOCKET,SO_REUSEADDR,&opt,sizeof(opt));sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(port);a.sin_addr.s_addr=INADDR_ANY;if(bind(server_socket,(sockaddr*)&a,sizeof(a))<0||listen(server_socket,128)<0){perror("bind/listen");close(server_socket);server_socket=-1;return;}std::cout<<"Listening on "<<port<<std::endl;std::vector<std::pair<std::thread,std::shared_ptr<std::atomic<bool>>>> workers;RedisCommandHandler handler;while(running){int fd=accept(server_socket,nullptr,nullptr);if(fd<0){if(running)perror("accept");break;}for(auto it=workers.begin();it!=workers.end();){if(it->second->load()){if(it->first.joinable())it->first.join();it=workers.erase(it);}else ++it;}auto done=std::make_shared<std::atomic<bool>>(false);workers.emplace_back(std::thread([fd,&handler,done](){std::string buf;char b[4096];while(true){ssize_t n=recv(fd,b,sizeof(b),0);if(n<=0)break;buf.append(b,n);if(buf.size()>64*1024*1024)break; // process complete RESP frames
while(!buf.empty()){size_t p=0;std::string req;if(buf[0]=='*'){auto e=buf.find("\r\n");if(e==std::string::npos)break;int count=atoi(buf.substr(1,e-1).c_str());p=e+2;bool complete=true;for(int i=0;i<count;i++){if(p>=buf.size()||buf[p]!='$'){complete=false;break;}e=buf.find("\r\n",p);if(e==std::string::npos){complete=false;break;}int len=atoi(buf.substr(p+1,e-p-1).c_str());p=e+2;if(len<0||p+(size_t)len+2>buf.size()){complete=false;break;}p+=len+2;}if(!complete)break;req=buf.substr(0,p);}else{auto e=buf.find('\n');if(e==std::string::npos)break;req=buf.substr(0,e+1);p=e+1;}buf.erase(0,p);auto out=handler.processCommand(req);size_t off=0;while(off<out.size()){auto w=send(fd,out.data()+off,out.size()-off,MSG_NOSIGNAL);if(w<=0){off=out.size();break;}off+=w;}}}close(fd);done->store(true);}),done);}
for(auto&w:workers){if(w.first.joinable())w.first.join();}
if(server_socket!=-1){RedisDatabase::getInstance().dump(dump_path);close(server_socket);server_socket=-1;}std::cout<<"Server stopped\n";}
