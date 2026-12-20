# Design Report (Summary)

The full design report is submitted as **`report.pdf`** in the project ZIP. This file is a short summary of it, so the two do not disagree.

## Project
BSAI Prerequisite Planner: a C++ console program for CS-250 (Fall 2026, SEECS, NUST). It models a degree plan as a directed prerequisite network (`prerequisite -> course`). Domain C (Course advisor network), smart-feature Track B (sorting-based ranking).

- Dataset: 38 courses, 47 prerequisite edges (`data/records.csv`, `data/edges.csv`). It is a BSAI-style example created by the team, not the official SEECS curriculum.

## Components
| # | Component | Structure | Core cost |
|---|-----------|-----------|-----------|
| 1 | Record storage | Singly linked list with tail pointer | insert Θ(1); find O(n) |
| 2 | Fast lookup | Chaining hash table | find Θ(1+α) average, O(n) worst |
| 3 | Network and reachability | Directed graph, BFS/DFS | Θ(V+E) |
| 4 | Smart feature (Track B) | Merge sort ranking by dependents | Θ(n log n) |

All four share one store: the linked list owns the records, and the other components point to the same nodes instead of copying them.

## Key results
- BFS from MT101 Calculus I reaches 17 courses (matches the hand trace).
- Ranking is by transitive dependents (ties by ascending ID); the top course is CS118 Programming Fundamentals with 22.
- Hash lookup vs linear scan (5 sizes, 50 to 50,000): the scan grows linearly, hashing stays almost flat.

## Testing
Six C++ test programs and 16 CLI scenarios, including the 5 required edge cases and the integration test. All pass with `-Wall -Wextra -fsanitize=address,undefined` and zero warnings (Linux).

## Known limitations
- The CLI (`src/main.cpp`) uses `std::vector` in the eligibility check. Components 1-4 use no STL containers.
- Topological order and the eligibility check go beyond the required scope.
- Duplicate-ID checking on load is O(n^2) in the worst case; the hash table has a fixed capacity.
- Timing results come from one unoptimised run on one machine.

## Team
Zainab Parveen (550827), Tayyba Bashir (541628), Amina Ahmad (542601), Abeera Nadeem (542629), Muhammad Amein (555912). Individual contributions are in `report.pdf`.
