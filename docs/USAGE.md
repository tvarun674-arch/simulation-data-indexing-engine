# Simulation Data Indexing Engine

Linux C++17 prototype. Build: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build`. Test: `ctest --test-dir build --output-on-failure`. Benchmark: `./build/eda_tool --benchmark`.

The immutable bulk-loaded B+ tree uses fanout 128, composite timestamp/record keys and linked leaves for inclusive range queries. Hash buckets map signal IDs to record offsets. A balanced interval tree augments each node with maximum subtree endpoint. POSIX mmap backs event records in an automatically removed temporary file. A mutex-protected LRU caches range results; immutable indexes permit independent concurrent reads. The cache serializes cache operations.

The synthetic benchmark builds one million events and executes 100,000 range queries across four workers, checking the total matches. CSV reports build and query milliseconds. Tests cover duplicate timestamps, leaf and internal boundaries, empty and reversed ranges, hash counts, interval queries against brute force, LRU eviction and concurrent reads.

Limitations: bulk-load only, indexes reside in RAM, no durable file format, no dynamic updates, no actual VCD ingestion, and no separate cache/hash/interval performance measurements. The workload is synthetic and does not establish production performance.
