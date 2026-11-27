#!/usr/bin/env python3
"""Failure detection and best-effort replica anti-entropy integration test."""
import os, socket, subprocess, tempfile, time, pathlib, binascii
BIN=os.path.abspath(os.path.join(os.path.dirname(__file__),'..','build','redis-server'))
PORTS=[18779,18780,18781]
def fnv(s):
    h=1469598103934665603
    for b in s.encode(): h=((h^b)*1099511628211)&((1<<64)-1)
    return h
def owner(key):
    ring=sorted((fnv(f'node{i}#{v}'),i) for i in range(1,4) for v in range(128))
    h=fnv(key)
    return next((node for point,node in ring if point>=h),ring[0][1])
def command(port,*args):
    req=f'*{len(args)}\r\n'.encode()
    for arg in args:
        b=str(arg).encode();req+=f'${len(b)}\r\n'.encode()+b+b'\r\n'
    with socket.create_connection(('127.0.0.1',port),timeout=3) as s:
        s.sendall(req);return s.recv(8192)
def start(i,root,spec):
    d=pathlib.Path(root,f'node{i+1}');d.mkdir(exist_ok=True)
    env=os.environ.copy();env.update(KV_NODE_ID=f'node{i+1}',KV_NODES=spec,KV_DATA_DIR=str(d),KV_REPLICATION_FACTOR='2')
    return subprocess.Popen([BIN,str(PORTS[i])],env=env,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
with tempfile.TemporaryDirectory() as root:
    spec=','.join(f'node{i+1}@127.0.0.1:{PORTS[i]}' for i in range(3))
    ps=[start(i,root,spec) for i in range(3)]
    try:
        for _ in range(60):
            try:
                if all(command(p,'PING')==b'+PONG\r\n' for p in PORTS): break
            except OSError: time.sleep(.1)
        else: raise RuntimeError('cluster did not start')
        key=next(f'rejoin:{i}' for i in range(10000) if owner(f'rejoin:{i}')==1)
        ps[1].terminate();ps[1].wait(timeout=3);time.sleep(1.3)
        response=command(PORTS[0],'SET',key,'recovered-value')
        assert response.startswith(b'-ERR local write committed'),response
        ps[1]=start(1,root,spec)
        deadline=time.time()+12
        encoded=binascii.hexlify(key.encode()).decode()
        while time.time()<deadline:
            wal=pathlib.Path(root,'node2','wal.log')
            if wal.exists() and encoded in wal.read_text(): break
            time.sleep(.25)
        else: raise AssertionError('rejoined replica did not receive missing value')
        assert command(PORTS[2],'GET',key)==b'$15\r\nrecovered-value\r\n'
        print('PASS: failure detection, degraded write semantics, replica rejoin resynchronization')
    finally:
        for p in ps:
            if p.poll() is None:p.terminate()
        for p in ps:
            try:p.wait(timeout=3)
            except subprocess.TimeoutExpired:p.kill()
