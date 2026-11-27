#!/usr/bin/env python3
"""Simple reproducible SET/GET benchmark; requires Python 3 only."""
import argparse, socket, time, statistics, threading
p=argparse.ArgumentParser();p.add_argument('--port',type=int,default=6379);p.add_argument('--requests',type=int,default=10000);p.add_argument('--clients',type=int,default=1);a=p.parse_args()
lat=[]; errors=0; lock=threading.Lock(); per=a.requests//a.clients

def command(s,*args):
    b=b'*%d\r\n'%len(args)
    for x in args:
        x=str(x).encode();b+=b'$%d\r\n'%len(x)+x+b'\r\n'
    s.sendall(b); return s.recv(4096)
def worker(tid,n):
    global errors
    try:
        s=socket.create_connection(('127.0.0.1',a.port),timeout=3)
        for i in range(n):
            key=f'bench:{tid}:{i}'
            t=time.perf_counter_ns();command(s,'SET',key,'value');command(s,'GET',key);d=(time.perf_counter_ns()-t)/1e6
            with lock:lat.append(d)
        s.close()
    except Exception:
        with lock:errors+=1
threads=[];start=time.perf_counter()
for t in range(a.clients):
    th=threading.Thread(target=worker,args=(t,per));th.start();threads.append(th)
for th in threads:th.join()
elapsed=time.perf_counter()-start;lat.sort()
def pct(q):return lat[min(len(lat)-1,int((len(lat)-1)*q))] if lat else float('nan')
print(f'port={a.port} clients={a.clients} operations={len(lat)*2} elapsed_s={elapsed:.3f} throughput_ops_s={len(lat)*2/elapsed:.1f} avg_pair_ms={statistics.mean(lat) if lat else 0:.3f} p50={pct(.50):.3f}ms p95={pct(.95):.3f}ms p99={pct(.99):.3f}ms errors={errors}')
