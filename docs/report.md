# CS-250 Final Project Report: BSAI Prerequisite Planner

> Assembled by Role 5 (Test & Integration).

## 1. Architecture Overview
- **Component 1 (Storage):** Linked list (`include/linked_list.h`, `src/linked_list.cpp`)
- **Component 2 (Fast Lookup):** Chaining hash table (`include/hash_table.h`, `src/hash_table.cpp`)
- **Component 3 (Network & Reachability):** Directed graph with BFS/DFS (`include/graph.h`, `src/graph.cpp`)
- **Component 4 (Smart Feature):** Merge sort ranking (`include/merge_sort.h`, `src/merge_sort.cpp`)

## 2. Hash vs. Linear-Scan Timing Comparison (Role 2)
*(Paste results from `tools/benchmark_lookup.cpp` here.)*

## 3. Test & Sanitizer Verification (Role 5)
- Unit tests (`>= 3` per component)
- 5 required edge cases
- Integration test
- Sanitizer (`-fsanitize=address,undefined`) output
