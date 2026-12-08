# Test fixtures

Tiny files for the edge cases in the proposal. Same CSV format as `data/` (first line is a header, no commas inside titles). Records files go with edges files as shown.

| Files | What it exercises | Expected result |
|---|---|---|
| `empty_records.csv` + `empty_edges.csv` | empty dataset | 0 courses, 0 edges, no crash, every lookup misses |
| `single_records.csv` + `empty_edges.csv` | single record | 1 course (id 1), 0 edges; it unlocks nothing |
| `duplicate_id_records.csv` | duplicate-ID insert rejected | line 4 (`2,CS999,...`) is rejected and reported; ids 1, 2, 3 are kept, and id 2 keeps the title `Data Structures Lite` |
| `small_records.csv` + `dangling_edges.csv` | edge to an id not in the records | line 3 (`2,99`) and line 4 (`98,3`) are rejected and reported; edges `1,2` and `3,4` are kept |
| `small_records.csv` + `cycle_edges.csv` | cycle safety | all 4 edges load; BFS and DFS from 1 end with 2, 3, 4; `hasCycle()` is true |
| `small_records.csv` + `loops_edges.csv` | repeated edge and self-prerequisite | line 3 (`1,2` again) and line 4 (`2,2`) are refused by `Graph::addEdge`; 1 edge is kept |

A forced hash collision depends on the hash function and table size Role 2 chooses, so that fixture belongs in Role 2's own tests.
