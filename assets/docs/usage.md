## velocache Usage Info

> [!IMPORTANT]    
> To start using velocache, complete the [installation and build procedures](../../README.md#installation--build).    
> Keep assets/cache_data.txt file open side-by -side to see the cache behavior and LRU logic in real-time.

### Time-to-Live (TTL)

Each entry expires **100 seconds after it is inserted** by default. The current CLI does not provide a way to configure this duration. In C++, `Cache::putValue` also accepts an optional third argument: a positive **absolute Unix timestamp in seconds** specifying the entry's expiration time; passing `0` (or omitting it) uses the default TTL.

```cpp
cache.putValue("session", "active");                 // expires after the default 100 seconds
cache.putValue("config", "value", 1893456000);        // expires at the supplied Unix timestamp
```

Expiration is checked when an entry is retrieved: an expired entry is removed and retrieval reports `Value NOT found (TTL expired)!`. Expired entries in the persistence file are skipped when the cache starts. There is no background expiration worker; LRU capacity eviction remains a separate policy.

### Running the daemon and client

The application has separate daemon and client processes. Start the daemon first;
it loads persisted entries, defaults to a capacity of **3**, and listens at
`/tmp/velocache.sock`. Set a different capacity with `--capacity` or `-c`.

```bash
make v_server v_cli
./build/v_server --capacity 10
```

In another terminal, launch the interactive client:

```bash
./build/v_cli
```

The client sends commands to the daemon, which owns the in-memory cache and
persists it to `assets/cache_data.txt`. The daemon saves on `SAVE` and during a
normal shutdown, including `SIGINT` (Ctrl+C) and `SIGTERM`. It handles local
Unix-socket clients; other local processes can use the same text protocol
directly. See the [daemon interface guide](daemon.md) for commands, responses,
and a non-C++ client example.

## The Benchmark tool

### Overview

The velocache benchmark suite is designed to measure and track performance metrics across different cache operations. It provides comprehensive latency analysis and throughput measurements with automated CSV logging for trend analysis.

### Running the Benchmark

1. Follow the build instructions for the benchmark tool and run the build file:
   ```bash
   make v_bench
   ```
   ```bash
   ./build/v_bench
   ```

2. The program executes **10,000 iterations** for both `getValue()` and `putValue()` operations and displays real-time metrics including:
   - **Throughput:** Operations per second (ops/sec)
   - **Latency Percentiles:** p50 (median), p95, and p99 tail latencies in microseconds
   - **Average Latency:** Mean latency across all operations

### CSV Logging & Data Persistence

Benchmark results are automatically logged to **`assets/benchmarks_log.csv`** with the following fields:

- **timestamp:** ISO 8601 formatted timestamp of the benchmark run
- **operation:** Operation type (PUT Writes or GET Reads)
- **p50_latency_us:** Median latency in microseconds
- **p95_latency_us:** 95th percentile latency in microseconds
- **p99_latency_us:** 99th percentile latency in microseconds

This allows for historical performance tracking and trend analysis across multiple benchmark runs.

### Sample Output

```txt
================================================
              velocache Benchmark
================================================
  PUT (Writes) Throughput : 1.0009e+06 ops/sec
  Latency Metrics (Microseconds):
    Average        : 0.999102 μs
    p50 (Median)   : 0.257 μs
    p95 Tail       : 1.369 μs
    p99 Tail       : 6.282 μs
------------------------------------------------
[✓] PUT (Writes) metrics successfully exported to assets/benchmarks_log.csv
________________________________________________

  GET (Reads)  Throughput : 2.53074e+06 ops/sec
  Latency Metrics (Microseconds):
    Average        : 0.395142 μs
    p50 (Median)   : 0.23 μs
    p95 Tail       : 0.762 μs
    p99 Tail       : 1.066 μs
------------------------------------------------
[✓] GET (Reads)  metrics successfully exported to assets/benchmarks_log.csv
________________________________________________
```

### CSV logging sample

```csv
timestamp,operation,p50_latency_us,p95_latency_us,p99_latency_us
2026-07-30T08:56:14Z,GET (Reads) ,0.2300,0.7620,1.0660
2026-07-30T08:59:41Z,PUT (Writes),0.2940,1.7170,6.3190
2026-07-30T08:59:41Z,GET (Reads) ,0.6710,1.5530,2.3880
2026-07-30T08:59:42Z,PUT (Writes),0.3030,1.7080,7.8340
2026-07-30T08:59:42Z,GET (Reads) ,0.3030,0.8170,1.2120
2026-07-30T08:59:47Z,PUT (Writes),0.2020,1.3040,6.1810
2026-07-30T08:59:47Z,GET (Reads) ,0.3220,0.9640,1.5240
```
