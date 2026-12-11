# CS-250 Final Project Report: BSAI Prerequisite Planner

Assembled by Role 5 (Test & Integration), 10 December 2026.

## 1. Architecture Overview
- **Storage:** The linked list owns one `Record` per accepted course. Tail insertion preserves file order; its destructor deletes all records.
- **Fast lookup:** The chaining hash table maps IDs to the same list nodes without copying or owning them. Hash collisions are handled by bucket chains.
- **Network:** The directed graph stores IDs and forward/reverse adjacency lists. An edge means prerequisite -> dependent course. Its internal ID index uses open addressing. BFS provides shortest-hop depths; iterative DFS provides depth-first reachability. Both mark visited vertices to avoid repeats and terminate on cycles.
- **Ranking:** Merge sort orders pointers to shared nodes by transitive dependent count descending, breaking ties by ascending course ID. It leaves the linked-list order unchanged. The temporary pointer array is deleted after printing.
- **Integration:** `src/main.cpp` loads records into the list and hash index, registers every course with `addAllVertices`, then loads edges. Registering all courses preserves isolated IDs 6, 8 and 15. The hash index is destroyed before the course list, so its references remain valid during its lifetime.

The CLI exposes listing, indexed lookup (by numeric ID or case-insensitive course code), BFS dependents, BFS prerequisites with combined credit hours, ranking, topological order, and direct-prerequisite enrollment eligibility checking. Whole-line integer parsing handles malformed numbers, overflow and trailing junk. EOF exits cleanly even at a submenu. Missing files return failure; invalid CSV rows are reported and skipped. Cyclic datasets remain queryable but cannot produce a topological order.

### Data and expected results

The supplied dataset has **38 courses and 47 directed edges**. Calculus I (ID 3) reaches **17** courses; Data Structures (ID 5) reaches **20**. The top five courses by transitive importance are IDs **1, 2, 4, 5, 3**, with **22, 21, 21, 20, 17** dependents respectively. Expected values are recorded in `docs/expected_answers.md` and `tests/expected_answers.h`; `tools/gen_expected.py --check` independently checks their consistency with the CSV data.

### Complexity

| Operation | Time | Additional space |
|---|---|---|
| Linked-list lookup | O(V) | O(1) |
| Hash lookup | O(1) average, O(V) worst case | O(V + buckets) for the index |
| One BFS/DFS | O(V + E) | O(V) |
| Merge sort, after counts are computed | O(V log V) | O(V) |
| Full ranking, including V reachability queries | O(V(V + E) + V log V) | O(V) working space |
| Topological ordering / cycle detection | O(V + E) | O(V) |

The records loader checks duplicates by a list scan, so loading V valid records is O(V squared) in the worst case. The edge loader's linear seen-pair search can take O(E squared). These costs are acceptable for the small supplied dataset but matter when scaling it.

## 2. Hash vs. Linear-Scan Timing Comparison (Role 2)
Measured locally on Windows with MSYS2 GCC 16.2.0 using the Makefile's C++11 debug flags (`-Wall -Wextra -g`, no optimization), 10 December 2026. Each row averages 2,000 lookups. Both structures reference the same nodes; hash capacity is 2N + 1. Existing queries are spread across the IDs; missing queries force the list to scan every node.

| N | Query | List ns/lookup | Hash ns/lookup | Speedup |
|---:|---|---:|---:|---:|
| 50 | Existing | 78.9 | 6.3 | 12.4x |
| 50 | Missing | 149.6 | 6.2 | 23.9x |
| 200 | Existing | 283.9 | 6.2 | 45.8x |
| 200 | Missing | 548.6 | 5.1 | 107.6x |
| 1,000 | Existing | 1,885.8 | 15.5 | 121.7x |
| 1,000 | Missing | 3,850.9 | 6.0 | 636.5x |
| 5,000 | Existing | 9,471.8 | 22.4 | 422.8x |
| 5,000 | Missing | 19,294.2 | 6.8 | 2,816.7x |
| 20,000 | Existing | 59,183.7 | 57.4 | 1,031.1x |
| 20,000 | Missing | 151,492.4 | 6.6 | 22,953.4x |
| 50,000 | Existing | 230,637.4 | 47.6 | 4,840.2x |
| 50,000 | Missing | 654,809.9 | 5.0 | 129,665.3x |

Checksum: **152418000**. Results show the expected growth of linear scans while hashing stays much faster. These are single-run debug measurements, not production throughput estimates: timer resolution, cache state and system load affect the numbers. This benchmark uses a low hash load factor and does not measure adversarial collisions. Collision correctness is covered separately in tests.

Reproduce with `make benchmark`, then run `build/benchmark_lookup.exe` (Windows) or `./build/benchmark_lookup` (Linux).

## 3. Test & Sanitizer Verification (Role 5)
Local Windows verification completed with zero compiler warnings:

| Program / check | Result |
|---|---|
| Storage | All 8 tests passed |
| Hash table and edge loading | All tests passed; working-graph paths executed |
| Merge sort | All 6 tests passed |
| Graph | 34 tests, 235 checks; zero failures |
| Required edge cases | All 5 passed |
| Integration | Real dataset, invalid edges and cyclic dataset passed |
| CLI | All 16 scenarios passed |
| Expected-answer generator | Both generated files up to date |

The five required edge cases exercise empty CSVs, a single isolated record, duplicate-ID rejection preserving the first record, missing-ID lookup and forced collisions with a one-bucket hash table. Integration verifies every hash entry points to the list's exact node, every course's dependent count, BFS IDs and depths, prerequisite results, all 38 ranking positions, isolated courses, and unchanged storage order. Invalid-edge fixtures verify unknown endpoints, duplicates and self-loops are rejected. Cycle integration verifies traversal terminates, excludes the start, counts each reachable course once, and refuses a topological order.

`tools/test_cli.py` launches the actual binary and checks menu operations, malformed input, missing IDs, EOF, empty/single/cyclic datasets, invalid edges, help, and missing-file exit codes. Each launch has a timeout so a hung CLI fails the check.

Commands: `make all test test-cli check-data benchmark`.

### Sanitizer verification

**Passed on Linux GitHub Actions**, 10 December 2026, for implementation commit `704c13b`: [sanitizer verification run](https://github.com/AMEINo96/bsai-prerequisite-planner/actions/runs/48548798566).

The run completed dataset consistency checks, the planner build with `-fsanitize=address,undefined`, all six C++ test programs, all 14 CLI scenarios with the sanitized binary, and the normal benchmark. No sanitizer errors were reported. CI runs `make san` and `make test-san PYTHON=python3`; sanitizer objects are isolated in `build-san/` to prevent mixing flags with normal objects. Local Windows builds use MSYS2 GCC without sanitizers; the Linux run supplies the sanitizer evidence.

## 4. Limits and interpretation

- The dataset is a realistic BSAI-style example, not an official SEECS scheme of studies; its source owner documents this in `docs/role4_graph_and_data.md`.
- Reachability means downstream dependencies, not immediate eligibility. A course can require several prerequisites. Topological levels are dependency depths, not an optimized semester schedule.
- CSV parsing assumes no embedded commas or quotes in course titles. Invalid rows are skipped with diagnostics; the UI reports accepted counts.
- Cycles are detected and reported rather than silently interpreted as a valid prerequisite order.
- Core Components 1-4 use manually managed structures without STL containers; the CLI uses standard strings and streams for input/output.
