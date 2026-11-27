#include "cluster.hpp"
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <fcntl.h>
#include <poll.h>
#include <cerrno>
#include <condition_variable>
#include <filesystem>
#include <cstring>
#include <stdexcept>
#include <ctime>
#include <fcntl.h>
#include <sys/stat.h>

static std::string enc(const std::string&s){std::ostringstream o;for(unsigned char c:s)o<<std::hex<<std::setw(2)<<std::setfill('0')<<(int)c;return o.str();}
static std::string dec(const std::string&s){std::string o;for(size_t i=0;i+1<s.size();i+=2){unsigned x=0;std::istringstream(s.substr(i,2))>>std::hex>>x;o.push_back((char)x);}return o;}
static std::string bulk(const std::string&s){return "$"+std::to_string(s.size())+"\r\n"+s+"\r\n";}
static std::string arr(const std::vector<std::string>&v){std::string s="*"+std::to_string(v.size())+"\r\n";for(auto&a:v)s+=bulk(a);return s;}
static bool readExact(int fd,std::string& out,size_t n){char b[8192];while(n){ssize_t r=::recv(fd,b,std::min(n,sizeof(b)),0);if(r<=0)return false;out.append(b,static_cast<size_t>(r));n-=static_cast<size_t>(r);}return true;}
static bool readLine(int fd,std::string& out){char c;while(true){ssize_t r=::recv(fd,&c,1,0);if(r!=1)return false;out.push_back(c);if(out.size()>=2&&out.compare(out.size()-2,2,"\r\n")==0)return true;if(out.size()>1024*1024)return false;}}
static bool readResp(int fd,std::string& out){char type;if(::recv(fd,&type,1,MSG_WAITALL)!=1)return false;out.push_back(type);std::string line;if(!readLine(fd,line))return false;out+=line;if(type=='$'){long n=std::strtol(line.c_str(),nullptr,10);if(n<0)return true;if(n>64*1024*1024)return false;return readExact(fd,out,static_cast<size_t>(n)+2);}return type=='+'||type=='-'||type==':'||type=='*';}
uint64_t ClusterStore::hash(const std::string&s)const{uint64_t h=1469598103934665603ULL;for(unsigned char c:s){h^=c;h*=1099511628211ULL;}return h;}
ClusterStore::ClusterStore(){const char* e=getenv("KV_NODES");id_=getenv("KV_NODE_ID")?getenv("KV_NODE_ID"):"node1";data_dir_=getenv("KV_DATA_DIR")?getenv("KV_DATA_DIR"):".";if(const char*r=getenv("KV_REPLICATION_FACTOR"))rf_=std::max(1,atoi(r));if(const char*v=getenv("KV_VNODES"))vnodes_=std::max(1,atoi(v));if(e){std::stringstream ss(e);std::string x;while(std::getline(ss,x,',')){auto at=x.find('@'),co=x.rfind(':');if(at==x.npos||co==x.npos||co<at)continue;nodes_.push_back({x.substr(0,at),x.substr(at+1,co-at-1),atoi(x.substr(co+1).c_str())});}}if(nodes_.empty())nodes_.push_back({id_,"127.0.0.1",6379});std::sort(nodes_.begin(),nodes_.end(),[](auto&a,auto&b){return a.id<b.id;});std::filesystem::create_directories(data_dir_);for(const auto& n:nodes_)healthy_[n.id]=(n.id==id_);last_seen_[id_]=time(nullptr);load();snapshot_thread_=std::thread(&ClusterStore::snapshotLoop,this);health_thread_=std::thread(&ClusterStore::healthLoop,this);}
ClusterStore::~ClusterStore(){{std::lock_guard<std::mutex>l(stop_mu_);stopping_=true;}stop_cv_.notify_all();if(snapshot_thread_.joinable())snapshot_thread_.join();if(health_thread_.joinable())health_thread_.join();snapshot();}
ClusterStore::Node ClusterStore::owner(const std::string&k)const{uint64_t h=hash(k);bool found=false;uint64_t best=0;Node out=nodes_[0];for(auto&n:nodes_)for(int i=0;i<vnodes_;i++){auto x=hash(n.id+"#"+std::to_string(i));if((!found||x>=h)&&(!found||x<best)){found=true;best=x;out=n;}}if(!found){best=UINT64_MAX;for(auto&n:nodes_)for(int i=0;i<vnodes_;i++){auto x=hash(n.id+"#"+std::to_string(i));if(x<best){best=x;out=n;}}}return out;}
std::vector<ClusterStore::Node> ClusterStore::replicas(const std::string&k)const{std::vector<Node>o;auto p=owner(k);auto it=std::find_if(nodes_.begin(),nodes_.end(),[&](auto&n){return n.id==p.id;});size_t ix=it-nodes_.begin();for(size_t j=1;j<nodes_.size()&&o.size()<(size_t)rf_-1;j++)o.push_back(nodes_[(ix+j)%nodes_.size()]);return o;}
bool ClusterStore::rpc(const Node&n,const std::string&cmd,std::string&out,int ms)const{addrinfo hints{},*res=nullptr;hints.ai_socktype=SOCK_STREAM;hints.ai_family=AF_UNSPEC;auto port=std::to_string(n.port);if(getaddrinfo(n.host.c_str(),port.c_str(),&hints,&res))return false;int fd=-1;for(auto*p=res;p;p=p->ai_next){fd=socket(p->ai_family,p->ai_socktype,p->ai_protocol);if(fd<0)continue;fcntl(fd,F_SETFL,O_NONBLOCK);int rc=connect(fd,p->ai_addr,p->ai_addrlen);if(rc<0&&errno!=EINPROGRESS){close(fd);fd=-1;continue;}pollfd f{fd,POLLOUT,0};if(poll(&f,1,ms)<=0){close(fd);fd=-1;continue;}int err=0;socklen_t z=sizeof(err);getsockopt(fd,SOL_SOCKET,SO_ERROR,&err,&z);if(err){close(fd);fd=-1;continue;}fcntl(fd,F_SETFL,0);break;}freeaddrinfo(res);if(fd<0)return false;std::string req=cmd;size_t off=0;while(off<req.size()){auto w=send(fd,req.data()+off,req.size()-off,MSG_NOSIGNAL);if(w<=0){close(fd);return false;}off+=w;}timeval tv{ms/1000,(ms%1000)*1000};setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof(tv));bool received=readResp(fd,out);close(fd);if(!received)return false;return out.rfind("+OK",0)==0||out.rfind("$",0)==0||out.rfind(":",0)==0||out.rfind("+PONG",0)==0;}
void ClusterStore::append(const std::string&o,const std::string&k,const std::string&v,long long ex){
 std::string line=o+" "+enc(k)+" "+enc(v)+" "+std::to_string(ex)+"\n";
 int fd=::open((data_dir_+"/wal.log").c_str(),O_WRONLY|O_CREAT|O_APPEND,0644);
 if(fd<0)throw std::runtime_error("cannot open WAL: "+std::string(strerror(errno)));
 size_t off=0;while(off<line.size()){ssize_t n=::write(fd,line.data()+off,line.size()-off);if(n<0){int e=errno;::close(fd);throw std::runtime_error("WAL write failed: "+std::string(strerror(e)));}off+=static_cast<size_t>(n);}
 if(::fdatasync(fd)!=0){int e=errno;::close(fd);throw std::runtime_error("WAL fdatasync failed: "+std::string(strerror(e)));}::close(fd);
}
bool ClusterStore::apply(const std::string&o,const std::string&k,const std::string&v,long long ex,bool persist){
 std::lock_guard<std::mutex> l(mu_);bool changed=false;
 if(o=="S"){auto it=values_.find(k);changed=it==values_.end()||it->second.data!=v||it->second.expires!=ex;}
 else if(o=="D")changed=values_.count(k)>0;
 else if(o=="E"){auto it=values_.find(k);changed=it!=values_.end()&&it->second.expires!=ex;}
 if(!changed) return true;
 if(persist) append(o,k,v,ex);
 if(o=="S")values_[k]={v,ex};else if(o=="D")values_.erase(k);else if(o=="E"){auto it=values_.find(k);if(it!=values_.end())it->second.expires=ex;}return true;
}
void ClusterStore::load(){auto replay=[this](const std::string&path){std::ifstream f(path);std::string op,k,v;long long ex;while(f>>op>>k>>v>>ex){auto key=dec(k),val=dec(v);if(op=="S")values_[key]={val,ex};else if(op=="D")values_.erase(key);else if(op=="E"&&values_.count(key))values_[key].expires=ex;}};replay(data_dir_+"/snapshot.rdb");replay(data_dir_+"/wal.log");}
void ClusterStore::snapshot(){std::lock_guard<std::mutex>l(mu_);auto tmp=data_dir_+"/snapshot.rdb.tmp";std::ofstream f(tmp,std::ios::trunc);if(!f)return;for(auto&kv:values_)f<<"S "<<enc(kv.first)<<' '<<enc(kv.second.data)<<' '<<kv.second.expires<<'\n';f.flush();if(!f)return;f.close();int fd=::open(tmp.c_str(),O_RDONLY);if(fd<0)return;if(::fsync(fd)!=0){::close(fd);return;}::close(fd);std::error_code ec;std::filesystem::rename(tmp,data_dir_+"/snapshot.rdb",ec);if(!ec){int dfd=::open(data_dir_.c_str(),O_RDONLY|O_DIRECTORY);if(dfd>=0){::fsync(dfd);::close(dfd);}}}
void ClusterStore::snapshotLoop(){std::unique_lock<std::mutex>l(stop_mu_);while(!stop_cv_.wait_for(l,std::chrono::seconds(60),[this]{return stopping_;})){l.unlock();snapshot();l.lock();}}
void ClusterStore::healthLoop(){
 std::unique_lock<std::mutex> lk(stop_mu_);
 while(!stop_cv_.wait_for(lk,std::chrono::seconds(1),[this]{return stopping_;})){
  lk.unlock();
  for(const auto& n:nodes_){if(n.id==id_)continue;std::string out;bool ok=rpc(n,arr({"PING"}),out,500)&&out=="+PONG\r\n";std::lock_guard<std::mutex> h(health_mu_);healthy_[n.id]=ok;if(ok)last_seen_[n.id]=time(nullptr);}
  static int rounds=0;if(++rounds%5==0)synchronize();
  lk.lock();
 }
}
void ClusterStore::synchronize(){
 // Best-effort anti-entropy: import current values from each live primary for which this node is a replica.
 for(const auto& n:nodes_){if(n.id==id_)continue;{std::lock_guard<std::mutex> h(health_mu_);if(!healthy_[n.id])continue;}
  std::string out;if(!rpc(n,arr({"__DUMP"}),out,1500))continue;
  if(out.size()<5||out[0]!='$') continue;
  auto e=out.find("\r\n");
  if(e==std::string::npos) continue;
  long len=std::strtol(out.substr(1,e-1).c_str(),nullptr,10);
  if(len<0||e+2+static_cast<size_t>(len)>out.size()) continue;
  std::istringstream rows(out.substr(e+2,static_cast<size_t>(len)));std::string op,k,v;long long ex;
  while(rows>>op>>k>>v>>ex){auto key=dec(k);auto primary=owner(key);auto rs=replicas(key);if(primary.id==n.id&&std::any_of(rs.begin(),rs.end(),[&](const Node& x){return x.id==id_;}))apply(op,key,dec(v),ex,true);}
 }
}
std::string ClusterStore::execute(const std::vector<std::string>&a){if(a.empty())return "-ERR empty command\r\n";std::string c=a[0];std::transform(c.begin(),c.end(),c.begin(),::toupper);if(c=="__DUMP"){std::ostringstream rows;{std::lock_guard<std::mutex> l(mu_);for(const auto& kv:values_)if(kv.second.expires==0||kv.second.expires>time(nullptr))rows<<"S "<<enc(kv.first)<<" "<<enc(kv.second.data)<<" "<<kv.second.expires<<"\n";}return bulk(rows.str());}
if(c=="__APPLY"&&a.size()==5){try{apply(a[1],a[2],a[3],std::stoll(a[4]),true);return "+OK\r\n";}catch(...){return "-ERR apply failed\r\n";}}
if(c=="PING") return "+PONG\r\n";
if(c=="INFO"){std::ostringstream info;info<<"role:distributed\r\nnode_id:"<<id_<<"\r\nnodes:"<<nodes_.size()<<"\r\nreplication_factor:"<<rf_<<"\r\nconsistency:synchronous-primary-replica-best-effort\r\nwal_fsync:yes\r\nautomatic_failover:no\r\n";{std::lock_guard<std::mutex> h(health_mu_);for(const auto& x:healthy_){auto seen=last_seen_.find(x.first);info<<"node_"<<x.first<<":"<<(seen==last_seen_.end()?"unknown":(x.second?"up":"down"))<<"\r\n";}}return bulk(info.str());}
if(c!="SET"&&c!="GET"&&c!="DEL"&&c!="EXISTS"&&c!="EXPIRE"&&c!="TTL") return "";
if(a.size()<2) return "-ERR wrong number of arguments\r\n";
auto key=a[1];auto own=owner(key);if(own.id!=id_){std::string out;if(!rpc(own,arr(a),out))return "-ERR owner unavailable: "+own.id+"\r\n";return out;}
if(c=="GET"||c=="TTL"||c=="EXISTS"){std::lock_guard<std::mutex>l(mu_);auto it=values_.find(key);if(it!=values_.end()&&it->second.expires>0&&it->second.expires<=time(nullptr)){values_.erase(it);it=values_.end();}if(c=="GET")return it==values_.end()?"$-1\r\n":bulk(it->second.data);if(c=="EXISTS")return ":"+std::to_string(it!=values_.end())+"\r\n";if(it==values_.end())return ":-2\r\n";return ":"+std::to_string(it->second.expires==0?-1:it->second.expires-time(nullptr))+"\r\n";}
std::string op,val;long long ex=0;if(c=="SET"){if(a.size()!=3)return "-ERR SET key value\r\n";op="S";val=a[2];}else if(c=="DEL"){op="D";}else{if(a.size()!=3)return "-ERR command arguments\r\n";op="E";try{ex=time(nullptr)+std::stoll(a[2]);}catch(...){return "-ERR invalid seconds\r\n";}std::lock_guard<std::mutex>l(mu_);if(!values_.count(key))return ":0\r\n";}
try{apply(op,key,val,ex,true);}catch(const std::exception&e){return std::string("-ERR ")+e.what()+"\r\n";}auto cmd=arr({"__APPLY",op,key,val,std::to_string(ex)});bool all=true;for(auto&n:replicas(key)){std::string r;if(!rpc(n,cmd,r))all=false;}if(!all)return "-ERR local write committed; replica unavailable (retry may be required)\r\n";if(c=="DEL")return ":1\r\n";if(c=="EXPIRE")return ":1\r\n";return "+OK\r\n";}
