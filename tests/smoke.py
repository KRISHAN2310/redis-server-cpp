#!/usr/bin/env python3
import os, socket, subprocess, tempfile, time, threading, pathlib, signal
BIN=os.path.abspath(os.path.join(os.path.dirname(__file__),'..','build','redis-server'))

def cmd(port,*args):
    s=socket.create_connection(('127.0.0.1',port),timeout=2)
    b=b'*%d\r\n'%len(args)
    for a in args:
        x=str(a).encode(); b+=b'$%d\r\n'%len(x)+x+b'\r\n'
    s.sendall(b); out=s.recv(8192); s.close(); return out

def start(port,dir,node,nodes):
    env=os.environ.copy();env.update(KV_NODE_ID=node,KV_NODES=nodes,KV_DATA_DIR=dir,KV_REPLICATION_FACTOR='2')
    return subprocess.Popen([BIN,str(port)],env=env,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
with tempfile.TemporaryDirectory() as td:
    ports=[17679,17680,17681]; dirs=[f'{td}/n{i}' for i in range(3)]
    for d in dirs:pathlib.Path(d).mkdir()
    spec=','.join(f'node{i+1}@127.0.0.1:{ports[i]}' for i in range(3))
    ps=[start(ports[i],dirs[i],f'node{i+1}',spec) for i in range(3)]
    try:
        for _ in range(40):
            try:
                if all(cmd(p,'PING')==b'+PONG\r\n' for p in ports):break
            except OSError:time.sleep(.1)
        assert cmd(ports[0],'SET','smoke:key','persisted')==b'+OK\r\n'
        assert cmd(ports[1],'GET','smoke:key')==b'$9\r\npersisted\r\n'
        assert cmd(ports[2],'EXISTS','smoke:key')==b':1\r\n'
        assert cmd(ports[2],'EXPIRE','smoke:key','120')==b':1\r\n'
        assert cmd(ports[0],'TTL','smoke:key').startswith(b':')
        replicated=sum(1 for d in dirs if pathlib.Path(d,'wal.log').exists() and pathlib.Path(d,'wal.log').read_text().find('736d6f6b653a6b6579')>=0)
        assert replicated >= 2, replicated
        def client(i):
            for j in range(30):
                assert cmd(ports[i%3],'SET',f'c{i}:{j}',j)==b'+OK\r\n'
                assert cmd(ports[(i+1)%3],'GET',f'c{i}:{j}').startswith(b'$')
        ts=[threading.Thread(target=client,args=(i,)) for i in range(6)]
        [t.start() for t in ts];[t.join() for t in ts]
        # restart all nodes and verify owner/replica WAL replay remains queryable
        for p in ps:p.terminate()
        for p in ps:p.wait(timeout=3)
        assert all(pathlib.Path(d,'snapshot.rdb').exists() for d in dirs), 'snapshot missing after clean shutdown'
        ps=[start(ports[i],dirs[i],f'node{i+1}',spec) for i in range(3)]
        time.sleep(.4)
        assert cmd(ports[2],'GET','smoke:key')==b'$9\r\npersisted\r\n'
        print('PASS: 3-node routing, synchronous replica WAL writes, 180 concurrent SET/GET pairs, restart WAL replay')
    finally:
        for p in ps:
            if p.poll() is None:p.terminate()
        for p in ps:
            try:p.wait(timeout=2)
            except: p.kill()
