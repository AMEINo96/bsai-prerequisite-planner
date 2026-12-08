# Role 4: Graph and Data

Owner: Role 4 (dataset, edges file, hand-computed expected answers, graph with BFS/DFS).
Component 3 of the proposal: network and reachability.

## 1. What this role delivers

| File | Purpose |
|---|---|
| `data/records.csv` | 38 courses (id, code, title, credit hours, semester) |
| `data/edges.csv` | 47 prerequisite edges, `prereq_id,course_id` |
| `data/fixtures/` | tiny files for the edge cases (see its README) |
| `include/graph.h`, `src/graph.cpp` | the graph: raw pointers, no STL, C++11 |
| `tests/test_graph.cpp` | 34 tests, 235 checks (unit tests plus tests on the real dataset) |
| `tests/expected_answers.h` | expected numbers for the C++ tests, shared with Roles 3 and 5 |
| `docs/expected_answers.md` | the same expected answers in readable form |
| `tools/gen_expected.py` | independent Python oracle that produces the two files above |

## 2. The dataset

38 courses over 8 semesters, 47 edges. It has the shapes the tests need:

* a long chain: Programming Fundamentals -> OOP -> Data Structures -> AI -> Machine Learning -> Final Year Project I -> Final Year Project II (longest prerequisite chain is 6 edges)
* diamonds (Calculus I reaches Machine Learning through both Linear Algebra and Probability) and a redundant edge (Discrete Mathematics -> Algorithms is also reachable through Data Structures)
* courses with several prerequisites (Machine Learning has 3) and with several dependents (Machine Learning unlocks 6 directly)
* three isolated courses with no edges at all (ids 6, 8, 15) and many courses that unlock nothing
* ids 1 to 5 match the example in the proposal: `5,CS250,Data Structures,4,3` and edge `2,5`

**Important:** this is a realistic BSAI-style plan, not a copy of the official SEECS scheme of studies. Before submission, check the course list against your real degree plan and correct titles, codes, credit hours and prerequisites. After any change run `python3 tools/gen_expected.py` (see section 7).

Rules the data follows, so every loader can stay simple:

* the first line of each file is a header
* no commas or quotes inside a title
* ids are unique positive integers; records are in ascending id order (this fixes the tie order in the ranking)
* every prerequisite is in a strictly earlier semester than its course (the script asserts this)
* edges are sorted by course id, then prerequisite id, so out-lists in the graph come out in ascending id order

## 3. The graph

`Graph` stores integer course ids only. It does not depend on `Record`, the linked list or the hash table, so it merges without conflicts. It keeps its own small id -> index table (open addressing, never more than half full) so lookups are O(1) without Role 2's code.

```cpp
Graph g;                                 // or Graph g(38): the argument is only a size hint
g.addVertex(5);                          // true if added, false if the id is already there
g.addEdge(2, 5);                         // true if added, false if refused (graph unchanged)
EdgeResult r = g.tryAddEdge(2, 5);       // same, but says why: EDGE_OK, EDGE_UNKNOWN_PREREQ,
                                         // EDGE_UNKNOWN_COURSE, EDGE_SELF_LOOP or EDGE_DUPLICATE
                                         // (EDGE_OK is 0: compare with EDGE_OK, never use `!`)
IdList out;                              // owns its arrays, frees them itself
g.bfsUnlocks(3, out);                    // everything Calculus I leads to, nearest first
for (int i = 0; i < out.count; ++i) printf("%d (hops %d)\n", out.ids[i], out.depth[i]);
g.dfsUnlocks / g.bfsPrereqs / g.dfsPrereqs
g.countUnlocked(id);                     // ranking metric, -1 if the id is unknown
g.directDependents(id); g.directPrereqs(id);
g.hasCycle(); g.topoOrder(out);          // topoOrder: depth = longest prerequisite chain (0 = none)
```

Behaviour worth knowing:

* Every traversal marks a course visited when it first reaches it, so it terminates on any data, including cycles. The start course is never listed, even if a cycle leads back to it.
* BFS `depth` is the fewest hops (shortest prerequisite chain). DFS `depth` is the depth in the DFS tree. DFS is iterative, so a chain of 50,000 courses does not overflow the stack (tested).
* If the start id is unknown a traversal returns `false` and sets `out.count = 0`.
* `addEdge` and `tryAddEdge` refuse a self-prerequisite and a repeated edge, in addition to the two rules in the proposal. To allow either, delete one `if` in `src/graph.cpp`.

| Operation | Time | Extra memory |
|---|---|---|
| `addVertex` | O(1) amortised | |
| `addEdge` | O(out-degree of the prerequisite) for the duplicate check | |
| `hasVertex`, `directDependents`, `directPrereqs` | O(1) | |
| BFS / DFS / `countUnlocked` / `hasCycle` / `topoOrder` | O(V + E) | O(V) |
| ranking every course (V calls of `countUnlocked`) | O(V(V + E)), about 3,000 steps here | O(V) |

## 4. What the other roles need from this

**Role 1 (storage):** keep `records.csv` order in the linked list (insert at the tail). Skip the header line. Courses are ranked with ties in file order, so the order must be preserved.

**Role 2 (validation and lookup):** `Graph::addEdge` returns a plain `bool`, as your loader expects. `Graph::tryAddEdge` returns the reason (`edgeResultText(r)` gives a message). **Every record must be added to the graph as a vertex, not only the courses that appear in an edge.** Otherwise isolated courses (ids 6, 8 and 15 in our data) are missing, `countUnlocked` returns -1 for them, and the ranking is wrong. Before `loadEdgesCSV`, call `graph.addVertex(node->data.id)` for every node in the list (in `main.cpp`, or at the top of `loadEdgesCSV` if it receives the list). The duplicate-ID rule is Role 1's loader, which already rejects a repeated id with the first row winning.

**Role 3 (ranking):** use `graph.countUnlocked(course->id)` as the sort key (most first). The expected order is in `docs/expected_answers.md` and `tests/expected_answers.h` as `kRankByTransitive`. A stable merge sort gives exactly that order. **Decision needed from the team:** "how many courses depend on them" can mean all courses that need it directly or indirectly (our default) or only direct dependents. `kRankByDirect` holds the expected order for the second reading.

**Role 5 (integration):** build and test commands are in section 6. The integration checks "BFS matches a hand-computed answer" and "ranking matches a hand-computed answer" can include `tests/expected_answers.h` directly. Add `build/` to `.gitignore`.

## 5. Hand-computed answer: what Calculus I (id 3) unlocks

Out-lists from `edges.csv`: 3 -> {9, 12, 14}; 9 -> {20, 21, 26, 28}; 12 -> {19, 21, 31}; 14 -> {20}; 19 -> {21, 24, 37}; 21 -> {26, 27, 28, 31, 32, 34}; 26 -> {33}; 27 -> {33}; 28 -> {38}; 31 -> {38}; 34 -> {36}. Courses 20, 24, 32, 33, 36, 37, 38 unlock nothing.

| Level | Courses found (queue order) | How |
|---|---|---|
| 1 | 9, 12, 14 | direct dependents of 3 |
| 2 | 20, 21, 26, 28, 19, 31 | from 9: 20, 21, 26, 28; from 12: 19 and 31 (21 already found); from 14: 20 already found |
| 3 | 27, 32, 34, 33, 38, 24, 37 | from 21: 27, 32, 34; from 26: 33; from 28: 38; from 19: 24, 37 |
| 4 | 36 | from 34 |

Total 3 + 6 + 7 + 1 = **17 courses**. This matches `kUnlockBfsIds_3` and a separate literal typed into `test_dataset_calculus_bfs_by_hand`.

DFS preorder follows the same out-lists but goes deep first: 9, 20, 21, 26, 33, 27, 28, 38, 31, 32, 34, 36, 12, 19, 24, 37, 14.

The full table (every course's dependents, the ranking, Data Structures, and the prerequisites of Robotics) is in `docs/expected_answers.md`. Trace at least two more by hand yourself, for example Data Structures (id 5, answer 20 courses), so you can explain the method.

## 6. Build and test

```
mkdir -p build
g++ -std=c++11 -Wall -Wextra -g -fsanitize=address,undefined -Iinclude -Itests src/graph.cpp tests/test_graph.cpp -o build/test_graph
build/test_graph            # run from the repo root; or: build/test_graph path/to/data
python3 tools/gen_expected.py --check
```

Last run: zero warnings (also clean with `-Wpedantic -Wshadow`), 34 tests, 235 checks, no sanitizer reports, no leaks.

What the tests cover: empty graph, single vertex, duplicate vertex, every edge-validation result, diamond BFS and DFS, backward traversals, three kinds of cycle (cycle, cycle with a tail, forced cycle on the real data), redundant edge, disconnected parts, unknown start, topological order, reuse of `IdList`, 3,100 vertices with colliding ids, a 50,000-course chain, the full dataset against the oracle (BFS, DFS, prerequisites, all 38 counts, topological levels), and each fixture.

The tests were also checked by deliberately breaking the library in 11 ways (wrong depth, no duplicate check, wrong direction, no cycle report, table that never grows and so on); every break that changes behaviour makes a test fail.

## 7. When the data changes

1. Edit `data/records.csv` or `data/edges.csv`.
2. `python3 tools/gen_expected.py` refreshes `tests/expected_answers.h` and `docs/expected_answers.md` and stops with a message if the data breaks a rule.
3. Three tests hold literals for the current data and need a manual update: `test_dataset_calculus_bfs_by_hand` (hand trace of id 3), `test_dataset_isolated_courses` (ids 6, 8, 15) and the two spot checks at the end of `test_expected_tables_are_consistent`. The start ids in `tools/gen_expected.py` (`UNLOCK_STARTS`, `PREREQ_STARTS`) must still exist.
4. Run the build in section 6, then `--check`.

## 8. Suggested branches, commits and checkpoints

Roles 2 and 4 start light, so Checkpoint 1 is the dataset and the paper work; the graph follows once the graph lecture is covered in Week 15. Everything here is written and tested, so split it into reviewable pull requests rather than one large push. Commit under your own account.

| Branch | Commits |
|---|---|
| `feature/dataset` | `data: add records.csv with 38 courses` / `data: add edges.csv with 47 prerequisite edges` / `data: add edge-case fixtures` |
| `feature/expected-answers` | `tools: add gen_expected oracle` / `docs: add hand-computed answer for Calculus I` / `tests: add expected_answers.h` |
| `feature/graph-core` | `graph: add vertex table and addVertex with unit test` / `graph: add addEdge with validation and unit test` |
| `feature/graph-bfs-dfs` | `graph: add BFS unlocks with unit test` / `graph: add iterative DFS with unit test` / `graph: add prerequisite traversals` |
| `feature/graph-cycles` | `graph: add cycle detection and topological order` / `tests: add dataset tests against the oracle` |

Run the sanitizer build and `--check` before opening each pull request.
