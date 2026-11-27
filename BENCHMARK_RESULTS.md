# Benchmark results

Final-source measurements in this execution container: Linux x86_64, 3 visible CPUs, 5.8 GiB RAM. CMake Release build with the system C++17 compiler. Workload: 4 concurrent persistent TCP clients, each issuing 2,000 sequential SET+GET pairs (4,000 operations total), Python benchmark client. One standalone process vs. three-node cluster with replication factor 2.

| Metric | Single node | 3-node cluster |
|---|---:|---:|
| Operations | 4,000 | 4,000 |
| Elapsed | 0.852 s | 0.898 s |
| Throughput | 4,695.1 ops/s | 4,452.5 ops/s |
| Average pair latency | 1.649 ms | 1.775 ms |
| P50 pair latency | 1.331 ms | 1.642 ms |
| P95 pair latency | 3.661 ms | 2.842 ms |
| P99 pair latency | 6.059 ms | 4.325 ms |
| Worker errors | 0 | 0 |

Raw single-node output: `port=18879 clients=4 operations=4000 elapsed_s=0.852 throughput_ops_s=4695.1 avg_pair_ms=1.649 p50=1.331ms p95=3.661ms p99=6.059ms errors=0`

Raw cluster output: `port=18880 clients=4 operations=4000 elapsed_s=0.898 throughput_ops_s=4452.5 avg_pair_ms=1.775 p50=1.642ms p95=2.842ms p99=4.325ms errors=0`

This short closed-loop run measured slightly lower cluster throughput and higher average/p50 latency. Tail latency varied between runs; do not infer a general p95/p99 advantage from one small sample. The results are measurements, not performance guarantees; rerun on the target machine. This test is not a replacement for redis-benchmark and does not test pipelining, open-loop saturation, mixed payload sizes or long-duration stability.
