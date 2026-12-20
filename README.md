# BSAI Prerequisite Planner

**CS-250 Semester Project · BSAI-2K25-A · Fall 2026 · SEECS, NUST**  
**Instructor:** Mr. Saud Kamran

A C++ console program that models the BSAI degree plan as a directed prerequisite network (`prerequisite -> course`), loads courses and prerequisite links from CSV files, indexes them without STL containers in Components 1–4, and answers advising queries such as:
- *"What does Calculus I unlock?"*
- *"Which courses are the most important prerequisites?"*

---

## Project Structure

```text
bsai-prerequisite-planner/
├── data/                   # Course & prerequisite CSV datasets
│   ├── records.csv         # id,code,title,credit_hours,semester
│   └── edges.csv           # prereq_id,course_id
├── include/                # Header files (.h) for all components
│   ├── record.h            # Shared Course/Record struct (Role 1)
│   ├── linked_list.h       # Component 1: Singly/Doubly linked list (Role 1)
│   ├── csv_loader.h        # Records & edges CSV loaders (Roles 1 & 2)
│   ├── hash_table.h        # Component 2: Chaining hash table (Role 2)
│   ├── graph.h             # Component 3: Directed graph + BFS/DFS (Role 4)
│   └── merge_sort.h        # Component 4: Merge sort ranking (Role 3)
├── src/                    # Implementation files (.cpp) & main.cpp
│   ├── linked_list.cpp     # Role 1
│   ├── csv_loader.cpp      # Roles 1 & 2
│   ├── hash_table.cpp      # Role 2
│   ├── merge_sort.cpp      # Role 3
│   ├── graph.cpp           # Role 4
│   └── main.cpp            # Role 5: CLI & integration
├── tests/                  # Unit, edge-case, and integration tests
│   ├── test_storage.cpp    # Role 1 (>= 3 unit tests)
│   ├── test_hash_table.cpp # Role 2 (>= 3 unit tests)
│   ├── test_merge_sort.cpp # Role 3 (>= 3 unit tests)
│   ├── test_graph.cpp      # Role 4 (>= 3 unit tests)
│   ├── test_edge_cases.cpp # Role 5 (5 required edge cases)
│   └── test_integration.cpp# Role 5 (end-to-end integration test)
├── tools/                  # Timing & utility programs
│   └── benchmark_lookup.cpp# Role 2: Hash vs linear-scan timing
├── docs/                   # Documentation & reports
│   ├── expected_answers.md # Role 4: Hand-computed BFS & ranking answers
├── Makefile                # Build & test automation (Role 5)
├── README.md
└── report.pdf              # Design report (assembled by Role 5)
```

---

## Coding Conventions

- **Language and build:** C++11, `g++ -std=c++11 -Wall -Wextra -g` (plus `-fsanitize=address,undefined` on Linux). Zero warnings is required.
- **File layout:** one component per header/source pair. Headers go in `include/`, implementations in `src/`, tests in `tests/`, timing/utility programs in `tools/`, data files in `data/`.
- **File names:** `snake_case` (`linked_list.h`, `hash_table.cpp`, `test_graph.cpp`). Include guards are `UPPER_SNAKE_CASE_H`.
- **Naming:** types are `PascalCase` (`LinkedList`, `ListNode`, `HashTable`, `Graph`); functions and methods are `camelCase` (`findById`, `loadRecordsCSV`, `mergeSortByImportance`); struct fields and local variables are `snake_case` (`credit_hours`, `unlocked_count`); private data members end with an underscore (`n_`, `m_`, `cap_`).
- **Formatting:** 4-space indentation, no tabs, opening brace on the same line, one statement per line.
- **Comments:** Doxygen-style `/** @brief ... */` on classes and public functions, noting which role owns them.
- **Memory:** raw pointers with manual `new`/`delete`. Every class that allocates has a destructor that frees everything; copying is disabled (`= delete`) where a shallow copy would be unsafe. The hash table, ranking array and CLI hold pointers to the linked list's nodes and never own them.
- **Library rule:** no STL containers (`vector`, `list`, `deque`, `stack`, `queue`, `map`, `unordered_map`, `set`, `priority_queue`) in Components 1-4. `std::string` and standard I/O are allowed.
- **Input handling:** loaders print `Rejected line N: reason` to `std::cerr` and skip invalid rows (duplicate IDs, edges to unknown IDs, malformed numbers, self-loops, repeated edges); a missing file returns a nonzero exit code.
- **Tests:** every component has at least 3 unit tests with known expected output, plus the 5 required edge cases and an integration test; every member writes the tests for their own code.

---

## Team Roles (CLO5 Ownership)

| # | Member | Role | What You Own | Primary Files |
|---|--------|------|--------------|---------------|
| 1 | Zainab Parveen (550827) | **Storage** | Shared `Record` struct, linked list, records-file loader, Component 1 unit tests | `include/record.h`, `include/linked_list.h`, `src/linked_list.cpp`, `src/csv_loader.cpp` (records), `tests/test_storage.cpp` |
| 2 | Tayyba Bashir (541628) | **Validation & Lookup** | Edges-file loader with validation, hash table (chaining), hash-vs-scan timing comparison | `include/hash_table.h`, `src/hash_table.cpp`, `src/csv_loader.cpp` (edges), `tests/test_hash_table.cpp`, `tools/benchmark_lookup.cpp` |
| 3 | Amina Ahmad (542601) | **Smart Feature** | Merge sort ranking over the shared store, unit tests | `include/merge_sort.h`, `src/merge_sort.cpp`, `tests/test_merge_sort.cpp` |
| 4 | Abeera Nadeem (542629) | **Graph & Data** | Dataset (`20–60` courses), edges file, hand-computed expected answers, graph with BFS/DFS | `data/records.csv`, `data/edges.csv`, `include/graph.h`, `src/graph.cpp`, `tests/test_graph.cpp`, `docs/expected_answers.md` |
| 5 | Muhammad Amein (555912) | **Test & Integration** | `Makefile`, test harness, 5 edge cases, sanitizer builds, `main.cpp`, report assembly | `Makefile`, `src/main.cpp`, `tests/test_edge_cases.cpp`, `tests/test_integration.cpp`, `report.pdf` |

---

## Build & Run

> **Rule:** Build with `-std=c++11 -Wall -Wextra -g` (and `-fsanitize=address,undefined` on Linux/macOS/WSL/CI). Zero warnings is a graded item.

```bash
# Build main executable (standard debug build)
make

# Build with AddressSanitizer + UndefinedBehaviorSanitizer (Linux/WSL/CI)
make san

# Run all tests
make test

# Run tests with sanitizers (Linux/WSL/CI)
make test-san

# Clean build artifacts
make clean
```

Run the planner **from the repository root** after building:

```powershell
# Windows / PowerShell
.\build\bsai_planner.exe
```

```bash
# Linux / WSL
./build/bsai_planner
```

The menu lists courses, finds a course by numeric ID or course code (case-insensitive),
shows downstream dependents or prerequisites with BFS (including total prerequisite
credit hours), ranks courses by total distinct dependents, shows a topological
prerequisite order, and checks enrollment eligibility against completed courses.
Enter `0` to exit; end-of-input also exits. Non-numeric menu choices, unknown
courses, and out-of-range options are reported without terminating the session.

Default input files are `data/records.csv` and `data/edges.csv`. Pass both paths
to use another dataset, for example:

```powershell
.\build\bsai_planner.exe data/fixtures/single_records.csv data/fixtures/empty_edges.csv
```

Missing files return a nonzero exit code. Invalid CSV rows are reported and
skipped by the loaders. Cycles produce a warning and prevent topological ordering;
reachability queries remain cycle-safe. An unlock query reports direct and
indirect dependents; it does not determine immediate enrollment eligibility.
Ranking uses transitive dependent count descending, then course ID ascending.

The included 38-course, 47-edge dataset is a BSAI-style example, not an official
SEECS degree plan. See `docs/role4_graph_and_data.md` for its assumptions.

### Verification and benchmark

```bash
make test                  # Six C++ test programs, including integration
make test-cli              # 16 CLI scenarios; requires Python 3
make check-data            # Verify generated expected answers match the CSVs
make benchmark             # Build the lookup benchmark
```

Run `build/benchmark_lookup.exe` on Windows or `./build/benchmark_lookup` on Linux.
Use `PYTHON=python3` with make if that is your Python command.
Sanitizer builds use a separate `build-san/` directory, so switching between
normal and sanitizer builds does not mix object files. On Linux/WSL,
`make san` builds the sanitized planner and `make test-san PYTHON=python3`
runs both the C++ suite and CLI scenarios with ASan and UBSan.
Use `make BUILD_DIR=build-san clean` to remove sanitizer artifacts.

Quick demo: choose `3`, then course ID `3` (Calculus I) to see 17 dependents;
choose `5`, then `5` to see the top five prerequisite courses.

---

## GitHub Workflow

1. **Never push directly to `main`.** `main` is protected.
2. Create a feature branch for every task:
   - e.g. `feature/storage-linkedlist`, `feature/hash-table`, `feature/merge-sort`, `feature/graph-bfs`
3. Commit under your own GitHub account with clear prefixes:
   - e.g. `storage: add findById with unit test`
4. Run the sanitizer build (`make test-san` or CI) before opening a Pull Request.
5. Open a PR into `main`, link the corresponding GitHub Issue & Milestone (`Checkpoint 1`, `Checkpoint 2`, `Checkpoint 3`, `Final`), and get **1 reviewer** approval before merging.
