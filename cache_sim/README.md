# Cache Simulator

A flexible and extensible cache simulator supporting two advanced cache architectures: **Set-Associative Cache** and **V-Way Cache**. Designed to process memory access traces and report detailed performance statistics, this simulator supports a two-level cache hierarchy and is suitable for research, education, and systems analysis.

---

## 🚀 Features

- **Set-Associative Cache**  
  Traditional set-associative cache with configurable size, block size, and associativity.

- **V-Way Cache**  
  Advanced cache architecture featuring tag duplication ratio (TDR) and reuse counters.

- **Two-Level Cache Hierarchy**  
  Simulates both L1 and L2 cache levels for more realistic modeling.

- **Comprehensive Statistics**  
  Outputs detailed metrics, including read/write counts, misses, writebacks, and victim distances.

- **Trace File Input**  
  Accepts memory access traces from external files for simulation input.


---

## 🧠 Cache Architectures

### 🔹 Set-Associative Cache

- **Structure**: Divided into sets, each containing a fixed number of blocks (ways).
- **Replacement Policy**: Uses LRU to evict the least recently accessed block in a set.
- **Write Policy**: Supports write-back + write-allocate (WBWA) policy.

### 🔸 V-Way Cache

- **Structure**: Similar to set-associative, but the number of tag slots (ways) in each set can vary based on usage.
- **Tag Duplication Ratio (TDR)**: Controls the number of tags stored per set. For instance, a TDR of 2 means each set can hold twice as many tags as blocks.
- **Replacement Policy**: 
    - LRU policy to evict the least recently used tag entry in a set from tag store.
    - Global Reuse Replacement Policy to evict the data victim from the data store.
- **Write Policy**: Supports write-back + write-allocate (WBWA) policy.
- **Reuse Counters**: Each block has a reuse counter that tracks how many times it has been accessed since its last eviction.

**Key Metrics**:
- **Average Victim Distance**: Measures the average reuse distance for evicted blocks.
- **Worst Victim Distance**: Captures the longest time a useful block was kept before eviction.

---

## 📁 Project Structure

```
vway/
├── base/
│   └── base_cache.h                # Abstract base class for all cache types
├── set_associative/
│   ├── set_associative_cache.cpp  # Set-Associative Cache implementation
│   └── set_associative_cache.h    # Header for Set-Associative Cache
├── vway/
│   ├── vway_cache.cpp             # V-Way Cache implementation
│   └── vway_cache.h               # Header for V-Way Cache
├── cache_sim.cpp                  # Main simulation driver
└── Makefile                       # Build configuration
```

---

## 🛠️ Build Instructions

1. Ensure `g++` is installed (version 13 or higher recommended).
2. Build the project using the provided `Makefile`:

   ```bash
   make
   ```

3. The output binary will be named `cache_sim`.

---

## ▶️ Usage

Run the simulator with the following command:

```bash
./cache_sim <L1_SIZE> <L1_BLOCK_SIZE> <L1_ASSOC> <L1_TDR> <L2_SIZE> <L2_BLOCK_SIZE> <L2_ASSOC> <L2_TDR> <trace_file>
```

### Arguments

- `L1_SIZE`        – L1 cache size in bytes  
- `L1_BLOCK_SIZE`  – Block size for L1 cache in bytes  
- `L1_ASSOC`       – Associativity of the L1 cache  
- `L1_TDR`         – Tag Duplication Ratio for L1 (use `0` for Set-Associative)  
- `L2_SIZE`        – L2 cache size in bytes (`0` to disable L2)  
- `L2_BLOCK_SIZE`  – Block size for L2 cache  
- `L2_ASSOC`       – Associativity of the L2 cache  
- `L2_TDR`         – Tag Duplication Ratio for L2 (use `0` for Set-Associative)  
- `trace_file`     – Path to the memory trace file  

### Examples

```bash
./cache_sim 32768 64 4 0 0 0 0 0 trace.txt
```

This simulates:
- L1: 32KB Set-Associative Cache (64B blocks, 4-way associative)
- L2: Disabled


```bash
./cache_sim 32768 64 4 0 65536 64 8 0 trace.txt
```
This simulates:
- L1: 32KB Set-Associative Cache (64B blocks, 4-way associative)
- L2: 64KB Set-Associative Cache (64B blocks, 8-way associative)


```bash
./cache_sim 32768 64 4 0 65536 64 8 2 trace.txt
```
This simulates:
- L1: 32KB Set-Associative Cache (64B blocks, 4-way associative)
- L2: 64KB V-Way Cache (64B blocks, 8-way associative, TDR=2)

---

## 📊 Output

The simulator prints the following statistics:

- **Reads** – Number of read operations  
- **Read Misses** – Misses during read operations  
- **Writes** – Number of write operations  
- **Write Misses** – Misses during write operations  
- **Writebacks** – Blocks written back to lower memory levels  
- **Average Victim Distance** – Average eviction distance (for V-Way Cache)
- **Worst Victim Distance** – Longest eviction distance observed  (for V-Way Cache)

---

