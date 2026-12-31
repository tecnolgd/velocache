<!--velocache architecture breakdown-->

# Architecture Overview

## 1. High-Level Design

The daemon hosts the cache and accepts newline-delimited commands from local client processes through a Unix domain socket. The interactive CLI is one client; clients do not include or link the cache implementation to perform GET/PUT operations.

The cache itself is built on two primary data structures that work in tandem to provide constant-time access and ordered eviction.

- The Core Components:      
    - **Doubly Linked List (DLL):** Manages the "recency" of data. The Head represents the most recently used (MRU) items, while the Tail represents the least recently used (LRU) items.

    - **Hash-Map (std::unordered_map):** Acts as a "GPS" for the cache. It stores keys and maps them directly to the memory address (pointer) of the corresponding node in the DLL. This allows for $O(1)$ lookups. 

    - **Persistence Manager:** A file-based serialization engine that handles "Hydration" (loading state into RAM) and "Dehydration" (saving RAM state to disk).     

## 2. Algorithmic Flow ($O(1)$ Complexity)  

- `Cache::getValue(const std::string& key)` Operation: 

    1. **Lookup:** Check the Hash-Map for the key. 
    2. **Cache Hit:** If found, use the pointer to jump directly to the DLL node.       
    3.  **Promote:** Remove the node from its current position in the DLL and re-insert it at the Head.     
    4.  **Return:** Return the value.      

- `Cache::putValue(const std::string& key, const std::string& value)` Operation:      

    1. **Check Existence:** If the key exists, update the value and Promote to Head.     
    2. **Check Capacity:** If the cache is full, the system identifies the node at the Tail (the oldest data).       
    3. **Evict:** Remove the Tail node from the DLL and erase its entry from the Hash-Map.       
    4. **Insert:** Create a new node at the Head and record its pointer in the Hash-Map.

- **TTL Expiration:**

    - Each node stores its expiration time as Unix epoch seconds. A normal `putValue` call assigns the default TTL of 100 seconds; the optional third C++ argument can supply a positive absolute expiration timestamp.
    - `getValue` checks expiration. If the timestamp is at or before the current time, it removes the node from both the DLL and Hash-Map and reports the expired-key miss. Updating a key replaces its value and expiration.
    - Expiration is lazy rather than background-driven: entries are purged when retrieved, and expired persisted entries are skipped during loading. TTL expiration is separate from LRU eviction.

- `getDumpData()` reads the persisted `assets/cache_data.txt` file for the CLI's dump view. It reflects the last saved snapshot, not necessarily every unsaved in-memory change.

- `Cache::store_cache_data()` Operation:  

    1. Similar file process to that of `printData()` with the data getting written instead of read.
    2. The data is written in a `tail-to-head` format so the least recently used item is saved first and the most recently used item is saved last.
    3. Respective output messages are displayed based on the result of the store operation.

- `Cache::clear_cache()` Operation:       

    1. **DLL Deallocation:** Traverse the list from `head` to `tail`, calling `delete` on each node to free dynamic heap memory.
    2. **Pointer Reset:** Set `head = nullptr` and `tail = nullptr` to eliminate dangling references.
    3. **Map Purge:** Execute `cacheMap.clear()` to remove all stale key-to-node memory addresses.
    4. **Disk Wiping:** Open storage file in truncation mode (`std::ios::trunc`) to sync disk state with the cleared cache.

- `exit(0)` Operation:      

    1. This operation triggers the `atexit()`-registered callback, which invokes `persistCacheOnExit()`.
    2. The `persistCacheOnExit()` function saves cache contents before shutdown. It does not necessarily clear the cache afterward, because the destructor will handle in-memory cleanup on normal program termination.

### Mermaid Overview

```mermaid
    flowchart TB
    Start -->Register[Register Shutdown Handlers]
    Register --> Load[Load valid data from the file] --> Menu
    Menu --> GetChoice[Get Validated Choice] --> Choice{Choice Is?}
    
    %% Option-1: Storage
    Choice -- 1: Storage --> InputUsers[Get Number of Users]
    InputUsers --> UserLoop{For Each User}
    UserLoop -- Loop Done --> Menu
    UserLoop -- Next User --> KeyInput[Get Validated Key & Value]
    KeyInput --> Duplicate{Is Key Duplicate?}
    
    Duplicate -- No ---> Put[Put Value in Cache] --> UserLoop
    Duplicate -- Yes --> Overwrite{Confirm Overwrite?}
    Overwrite -- Yes ---> Put
    Overwrite -- No --> UserLoop

    %% Option-2: Retrieval
    Choice -- 2: Data Retrieval --> GetKey[Get Validated Key]
    GetKey --> PrintVal[Print Retrieved Value] --> Menu

    %% Option-3: Display
    Choice -- 3: Cache Display --> Print[Print All Data] --> Menu

    %% Option-4: Save Cache
    Choice -- 4: Save Cache --> Save[Store Cache Data to File] --> Menu

    %% Option-5: Clear Cache
    Choice -- 5: Clear cache --> Clear[Clear nodes and set head, tail to `nullptr`] -- clear CacheMap --> Menu

    %% Option-6: Exit
    Choice -- 6: Exit --> Terminate[Server Terminated] --> Persist[Persist Cache via atexit] --> Stop

    %% Invalid Choice
    Choice -- Default/Invalid --> Invalid[Print Invalid Choice] --> Menu
```


## 3. Persistence & Hydration Logic 

One of velocache's unique features is its **Smart Hydration** policy.    

- **Tail-to-Head Serialization:** When saving the cache data to a file, velocache traverses the DLL from the Tail to the Head. 
- **Expiry Persistence:** Each serialized entry includes its expiration timestamp. On startup, entries whose expiry has passed are ignored rather than restored.

- **Why?**  When the system restarts and reads the file line-by-line, the items at the end of the file (**the Head/MRU items**) are the last to be inserted into the fresh DLL. This naturally pushes them to the Head of the new list, perfectly reconstructing the cache's "**state of mind**" from before the shutdown.        

## 4. Daemon and Client Interface

- `apps/server.cpp` starts an `AF_UNIX` stream socket at `/tmp/velocache.sock`, loads persisted cache data, and accepts client connections.
- `src/protocol.cpp` parses newline-terminated commands and formats newline-terminated replies. The protocol supports `GET` and `PUT` as well as `SAVE`, `DUMP`, `CLEAR`, and `QUIT`; see the [daemon interface guide](daemon.md).
- `apps/cli.cpp` is a separate interactive client that connects to the daemon. A client disconnect or `QUIT` ends that client session; it does not stop the daemon.
- The server currently handles connected clients sequentially and uses a single cache instance protected by cache-level mutexes.

```mermaid
flowchart LR
    CLI[Interactive CLI] -->|Unix socket commands| Daemon[velocache daemon]
    External[Other local process] -->|Unix socket commands| Daemon
    Daemon --> Cache[In-memory LRU cache]
    Daemon -->|load/save| File[(assets/cache_data.txt)]
```

## 5. Implementation Details (C++)

- **Memory Management:** Nodes are dynamically allocated. The system ensures that every Evict call triggers a proper delete to prevent memory leaks in long-running processes.  

- **Compiled Core:** The cache engine is implemented in `src/cache.cpp` and `include/cache.hpp`; the daemon owns the running cache instance.

- **Optimization:** The Makefile uses **-O3** for builds. Benchmark results depend on the machine and workload.
