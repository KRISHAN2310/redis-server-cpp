#pragma once
#include <string>
#include <vector>
#include <map>
#include <mutex>
#include <cstdint>
#include <thread>
#include <condition_variable>
#include <set>

class ClusterStore {
 struct Node { std::string id, host; int port; };
 struct Value { std::string data; long long expires=0; };
 std::vector<Node> nodes_; std::string id_, data_dir_; int rf_=2, vnodes_=128;
 std::map<std::string,Value> values_; mutable std::mutex mu_;
 std::thread snapshot_thread_, health_thread_; std::mutex stop_mu_; std::condition_variable stop_cv_; bool stopping_=false;
 mutable std::mutex health_mu_; std::map<std::string,bool> healthy_; std::map<std::string,long long> last_seen_;
 uint64_t hash(const std::string&) const; Node owner(const std::string&) const;
 std::vector<Node> replicas(const std::string&) const;
 bool rpc(const Node&, const std::string&, std::string&, int timeoutMs=700) const;
 bool apply(const std::string&,const std::string&,const std::string&,long long,bool persist);
 void load(); void snapshotLoop(); void healthLoop(); void snapshot(); void append(const std::string&,const std::string&,const std::string&,long long);
 void synchronize();
public:
 ClusterStore(); ~ClusterStore(); std::string execute(const std::vector<std::string>&);
 bool enabled() const { return nodes_.size()>1; }
};
