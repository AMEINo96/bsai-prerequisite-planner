#include <cassert>
#include <iostream>
#include "graph.h"

// Role 4 (Graph & Data): Add at least 3 unit tests for Graph BFS/DFS & cycle safety.
int main() {
    Graph g(16);
    assert(g.vertexCount() == 0);

    // TODO (Role 4): Test addVertex, addEdge, getUnlockedBFS, and cycle handling
    std::cout << "[test_graph] Skeleton checks passed.\n";
    return 0;
}
