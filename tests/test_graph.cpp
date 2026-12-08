// Unit and data tests for Component 3 (Graph). Role 4.
//
// Build and run from the repository root (one line):
//   g++ -std=c++11 -Wall -Wextra -g -fsanitize=address,undefined -Iinclude -Itests src/graph.cpp tests/test_graph.cpp -o build/test_graph && build/test_graph
//
// The dataset tests use a tiny loader of their own so this file does not depend
// on Role 1 or Role 2 code. Expected numbers come from tests/expected_answers.h,
// which tools/gen_expected.py produces independently of the C++ code.
#include "graph.h"
#include "expected_answers.h"

#include <cstdio>

static int g_checks = 0;
static int g_failures = 0;
static const char* g_dataDir = "data";

#define CHECK(cond)                                                        \
    do {                                                                   \
        ++g_checks;                                                        \
        if (!(cond)) {                                                     \
            ++g_failures;                                                  \
            std::printf("    FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        }                                                                  \
    } while (0)

// ------------------------------------------------------------- helpers

static bool idsAre(const IdList& l, const int* ids, int n) {
    if (l.count != n) return false;
    for (int i = 0; i < n; ++i) {
        if (l.ids[i] != ids[i]) return false;
    }
    return true;
}

static bool idsAndDepthsAre(const IdList& l, const int* ids, const int* depth, int n) {
    if (!idsAre(l, ids, n)) return false;
    for (int i = 0; i < n; ++i) {
        if (l.depth[i] != depth[i]) return false;
    }
    return true;
}

static bool listContains(const IdList& l, int id) {
    for (int i = 0; i < l.count; ++i) {
        if (l.ids[i] == id) return true;
    }
    return false;
}

static bool sameSet(const IdList& a, const IdList& b) {
    if (a.count != b.count) return false;
    for (int i = 0; i < a.count; ++i) {
        if (!listContains(b, a.ids[i])) return false;
    }
    return true;
}

static void addVertices(Graph& g, int first, int last) {
    for (int id = first; id <= last; ++id) g.addVertex(id);
}

// ------------------------------------------------- dataset test loader

static const int kMaxCourses = 64;
static const int kMaxEdges = 256;

struct Dataset {
    int ids[kMaxCourses];     // course ids in records.csv order
    int n;
    int badRows;              // rows that did not parse or hold sensible values
    int edgeFrom[kMaxEdges];
    int edgeTo[kMaxEdges];
    int edgeRows;             // edges read
    int edgesRejected;        // edges the graph refused
    bool opened;
};

// Titles never contain commas (documented rule for data/records.csv), so a
// plain sscanf is enough. The first line of each file is a header.
static void loadDataset(Graph& g, Dataset& d, const char* recordsFile = "records.csv",
                        const char* edgesFile = "edges.csv") {
    d.n = d.badRows = d.edgeRows = d.edgesRejected = 0;
    d.opened = false;
    char path[512];
    char line[512];

    std::snprintf(path, sizeof path, "%s/%s", g_dataDir, recordsFile);
    std::FILE* f = std::fopen(path, "r");
    if (!f) return;
    bool header = true;
    while (std::fgets(line, sizeof line, f)) {
        if (header) {
            header = false;
            continue;
        }
        int id = 0;
        int credits = 0;
        int sem = 0;
        if (std::sscanf(line, "%d,%*[^,],%*[^,],%d,%d", &id, &credits, &sem) != 3 ||
            credits < 1 || credits > 6 || sem < 1 || sem > 8 || d.n >= kMaxCourses) {
            ++d.badRows;
            continue;
        }
        if (g.addVertex(id)) {
            d.ids[d.n++] = id;
        } else {
            ++d.badRows;
        }
    }
    std::fclose(f);

    std::snprintf(path, sizeof path, "%s/%s", g_dataDir, edgesFile);
    f = std::fopen(path, "r");
    if (!f) return;
    header = true;
    while (std::fgets(line, sizeof line, f)) {
        if (header) {
            header = false;
            continue;
        }
        int p = 0;
        int c = 0;
        if (std::sscanf(line, "%d,%d", &p, &c) != 2 || d.edgeRows >= kMaxEdges) {
            ++d.badRows;
            continue;
        }
        d.edgeFrom[d.edgeRows] = p;
        d.edgeTo[d.edgeRows] = c;
        ++d.edgeRows;
        if (g.tryAddEdge(p, c) != EDGE_OK) ++d.edgesRejected;
    }
    std::fclose(f);
    d.opened = true;
}

// =============================================================================
// Unit tests: Graph on hand-made graphs
// =============================================================================

static void test_empty_graph() {
    Graph g;
    IdList out;
    CHECK(g.vertexCount() == 0);
    CHECK(g.edgeCount() == 0);
    CHECK(!g.hasVertex(1));
    CHECK(!g.hasEdge(1, 2));
    CHECK(g.idAt(0) == -1);
    CHECK(!g.bfsUnlocks(1, out));
    CHECK(!g.dfsPrereqs(1, out));
    CHECK(out.count == 0);
    CHECK(g.countUnlocked(1) == -1);
    CHECK(!g.hasCycle());
    CHECK(g.topoOrder(out));
    CHECK(out.count == 0);
}

static void test_single_vertex() {
    Graph g;
    IdList out;
    CHECK(g.addVertex(7));
    CHECK(g.vertexCount() == 1);
    CHECK(g.hasVertex(7));
    CHECK(g.idAt(0) == 7);
    CHECK(g.directDependents(7) == 0);
    CHECK(g.directPrereqs(7) == 0);
    CHECK(g.bfsUnlocks(7, out) && out.count == 0);
    CHECK(g.dfsUnlocks(7, out) && out.count == 0);
    CHECK(g.bfsPrereqs(7, out) && out.count == 0);
    CHECK(g.dfsPrereqs(7, out) && out.count == 0);
    CHECK(g.countUnlocked(7) == 0);
    CHECK(!g.hasCycle());
    CHECK(g.topoOrder(out) && out.count == 1 && out.ids[0] == 7 && out.depth[0] == 0);
}

static void test_duplicate_vertex_rejected() {
    Graph g;
    CHECK(g.addVertex(5));
    CHECK(!g.addVertex(5));
    CHECK(g.addVertex(6));
    CHECK(g.vertexCount() == 2);
    CHECK(g.idAt(0) == 5 && g.idAt(1) == 6 && g.idAt(2) == -1);
}

static void test_edge_validation() {
    Graph g;
    addVertices(g, 1, 3);
    CHECK(g.tryAddEdge(1, 2) == EDGE_OK);
    CHECK(g.tryAddEdge(99, 2) == EDGE_UNKNOWN_PREREQ);
    CHECK(g.tryAddEdge(1, 99) == EDGE_UNKNOWN_COURSE);
    CHECK(g.tryAddEdge(99, 98) == EDGE_UNKNOWN_PREREQ);  // prerequisite is checked first
    CHECK(g.tryAddEdge(2, 2) == EDGE_SELF_LOOP);
    CHECK(g.tryAddEdge(1, 2) == EDGE_DUPLICATE);
    // rejected edges must leave no trace
    CHECK(g.edgeCount() == 1);
    CHECK(g.directDependents(1) == 1 && g.directPrereqs(2) == 1);
    CHECK(g.directDependents(2) == 0 && g.directPrereqs(1) == 0);
    CHECK(g.hasEdge(1, 2) && !g.hasEdge(2, 1) && !g.hasEdge(1, 99));
    CHECK(g.directDependents(99) == -1 && g.directPrereqs(99) == -1);
}

// Role 2's loader writes `if (!graph.addEdge(...))`, so addEdge must be a plain
// bool: true when the edge was added.
static void test_add_edge_returns_plain_bool() {
    Graph g;
    addVertices(g, 1, 3);
    CHECK(g.addEdge(1, 2));
    CHECK(!g.addEdge(1, 2));   // duplicate
    CHECK(!g.addEdge(2, 2));   // self loop
    CHECK(!g.addEdge(1, 99));  // unknown course
    CHECK(!g.addEdge(99, 1));  // unknown prerequisite
    CHECK(g.addVertex(4));
    CHECK(!g.addVertex(4));
    CHECK(g.edgeCount() == 1);
}

// Role 2's tests build graphs as Graph(16) and Graph(4): the argument is only a hint.
static void test_constructor_size_hint() {
    const int hints[] = {-5, 0, 1, 4, 16, 1000};
    for (int h = 0; h < 6; ++h) {
        Graph g(hints[h]);
        bool allAdded = true;
        for (int id = 1; id <= 200; ++id) allAdded = allAdded && g.addVertex(id);  // more than a small hint
        CHECK(allAdded);
        CHECK(g.vertexCount() == 200);
        CHECK(g.addEdge(1, 2) && g.edgeCount() == 1);
    }
}

static void test_diamond_bfs_dfs() {
    // 1 -> 2 -> 4 and 1 -> 3 -> 4
    Graph g;
    IdList out;
    addVertices(g, 1, 4);
    g.addEdge(1, 2);
    g.addEdge(1, 3);
    g.addEdge(2, 4);
    g.addEdge(3, 4);

    const int bfsIds[] = {2, 3, 4};
    const int bfsDepth[] = {1, 1, 2};
    CHECK(g.bfsUnlocks(1, out));
    CHECK(idsAndDepthsAre(out, bfsIds, bfsDepth, 3));

    const int dfsIds[] = {2, 4, 3};
    const int dfsDepth[] = {1, 2, 1};
    CHECK(g.dfsUnlocks(1, out));
    CHECK(idsAndDepthsAre(out, dfsIds, dfsDepth, 3));

    CHECK(g.countUnlocked(1) == 3);
    CHECK(g.countUnlocked(2) == 1);
    CHECK(g.countUnlocked(4) == 0);
}

static void test_prereq_traversals() {
    Graph g;
    IdList out;
    addVertices(g, 1, 4);
    g.addEdge(1, 2);
    g.addEdge(1, 3);
    g.addEdge(2, 4);
    g.addEdge(3, 4);

    const int bfsIds[] = {2, 3, 1};
    const int bfsDepth[] = {1, 1, 2};
    CHECK(g.bfsPrereqs(4, out));
    CHECK(idsAndDepthsAre(out, bfsIds, bfsDepth, 3));

    const int dfsIds[] = {2, 1, 3};
    const int dfsDepth[] = {1, 2, 1};
    CHECK(g.dfsPrereqs(4, out));
    CHECK(idsAndDepthsAre(out, dfsIds, dfsDepth, 3));

    CHECK(g.bfsPrereqs(1, out) && out.count == 0);  // nothing is needed before course 1
}

static void test_cycle_is_safe() {
    // 1 -> 2 -> 3 -> 1
    Graph g;
    IdList out;
    addVertices(g, 1, 3);
    g.addEdge(1, 2);
    g.addEdge(2, 3);
    g.addEdge(3, 1);

    const int ids[] = {2, 3};
    const int depth[] = {1, 2};
    CHECK(g.bfsUnlocks(1, out));
    CHECK(idsAndDepthsAre(out, ids, depth, 2));  // terminates, start not listed
    CHECK(g.dfsUnlocks(1, out));
    CHECK(idsAndDepthsAre(out, ids, depth, 2));
    CHECK(g.countUnlocked(1) == 2);
    CHECK(g.countUnlocked(2) == 2);

    const int backIds[] = {3, 2};
    CHECK(g.bfsPrereqs(1, out));
    CHECK(idsAndDepthsAre(out, backIds, depth, 2));
    CHECK(g.dfsPrereqs(1, out));
    CHECK(idsAre(out, backIds, 2));

    CHECK(g.hasCycle());
    CHECK(!g.topoOrder(out));
    CHECK(out.count == 0);
}

static void test_cycle_with_tail() {
    // 1 -> 2 -> 3 -> 4 and 3 -> 2
    Graph g;
    IdList out;
    addVertices(g, 1, 4);
    g.addEdge(1, 2);
    g.addEdge(2, 3);
    g.addEdge(3, 2);
    g.addEdge(3, 4);

    const int fromOne[] = {2, 3, 4};
    const int depthOne[] = {1, 2, 3};
    CHECK(g.bfsUnlocks(1, out));
    CHECK(idsAndDepthsAre(out, fromOne, depthOne, 3));
    CHECK(g.dfsUnlocks(1, out));
    CHECK(idsAndDepthsAre(out, fromOne, depthOne, 3));

    const int fromTwo[] = {3, 4};  // 2 is on the cycle but is not listed for itself
    CHECK(g.bfsUnlocks(2, out));
    CHECK(idsAre(out, fromTwo, 2));
    CHECK(g.countUnlocked(4) == 0);
    CHECK(g.hasCycle());
}

static void test_redundant_edge_counts_once() {
    // 1 -> 2 -> 3 plus the shortcut 1 -> 3
    Graph g;
    IdList out;
    addVertices(g, 1, 3);
    g.addEdge(1, 2);
    g.addEdge(2, 3);
    g.addEdge(1, 3);

    const int ids[] = {2, 3};
    const int depth[] = {1, 1};
    CHECK(g.bfsUnlocks(1, out));
    CHECK(idsAndDepthsAre(out, ids, depth, 2));  // 3 sits at depth 1 through the shortcut
    CHECK(g.countUnlocked(1) == 2);
    CHECK(g.directDependents(1) == 2);

    CHECK(g.topoOrder(out));
    const int topoIds[] = {1, 2, 3};
    const int topoLevels[] = {0, 1, 2};  // longest chain to 3 is 1 -> 2 -> 3
    CHECK(idsAndDepthsAre(out, topoIds, topoLevels, 3));
}

static void test_disconnected_components() {
    Graph g;
    IdList out;
    addVertices(g, 1, 5);
    g.addEdge(1, 2);
    g.addEdge(3, 4);

    const int one[] = {2};
    const int three[] = {4};
    CHECK(g.bfsUnlocks(1, out) && idsAre(out, one, 1));
    CHECK(g.dfsUnlocks(3, out) && idsAre(out, three, 1));
    CHECK(g.bfsUnlocks(5, out) && out.count == 0);
    CHECK(g.countUnlocked(5) == 0);
}

static void test_unknown_start() {
    Graph g;
    IdList out;
    addVertices(g, 1, 2);
    g.addEdge(1, 2);
    CHECK(g.bfsUnlocks(1, out) && out.count == 1);
    CHECK(!g.bfsUnlocks(42, out));
    CHECK(out.count == 0);  // a failed call clears the result
    CHECK(!g.dfsUnlocks(42, out));
    CHECK(!g.bfsPrereqs(42, out));
    CHECK(!g.dfsPrereqs(42, out));
    CHECK(g.countUnlocked(42) == -1);
}

static void test_topo_order_small() {
    Graph g;
    IdList out;
    addVertices(g, 1, 3);
    g.addEdge(3, 1);
    g.addEdge(1, 2);
    g.addEdge(3, 2);
    const int ids[] = {3, 1, 2};
    const int levels[] = {0, 1, 2};
    CHECK(g.topoOrder(out));
    CHECK(idsAndDepthsAre(out, ids, levels, 3));
    CHECK(!g.hasCycle());
}

static void test_reuse_of_idlist() {
    Graph g;
    IdList out;
    addVertices(g, 1, 4);
    g.addEdge(1, 2);
    g.addEdge(2, 3);
    g.addEdge(3, 4);
    CHECK(g.bfsUnlocks(1, out) && out.count == 3);
    CHECK(g.bfsUnlocks(3, out) && out.count == 1 && out.ids[0] == 4);
    CHECK(g.bfsUnlocks(4, out) && out.count == 0);
}

// Many vertices force the id -> index table and the vertex array to grow
// several times. Ids that are multiples of 64, zero and negatives make the
// probe sequences collide a lot.
static void test_growth_and_collisions() {
    const int n = 3000;
    Graph g;
    IdList out;

    bool allAdded = true;
    for (int i = 0; i < n; ++i) allAdded = allAdded && g.addVertex(i * 64);
    for (int i = 1; i <= 100; ++i) allAdded = allAdded && g.addVertex(-i);
    CHECK(allAdded);
    CHECK(g.vertexCount() == n + 100);

    bool allFound = true;
    bool noneInvented = true;
    bool dupRejected = true;
    bool orderKept = true;
    for (int i = 0; i < n; ++i) {
        allFound = allFound && g.hasVertex(i * 64);
        noneInvented = noneInvented && !g.hasVertex(i * 64 + 1);
        dupRejected = dupRejected && !g.addVertex(i * 64);
        orderKept = orderKept && g.idAt(i) == i * 64;
    }
    for (int i = 1; i <= 100; ++i) allFound = allFound && g.hasVertex(-i);
    CHECK(allFound);
    CHECK(noneInvented);
    CHECK(dupRejected);
    CHECK(orderKept);
    CHECK(g.vertexCount() == n + 100);

    bool chained = true;
    for (int i = 0; i + 1 < n; ++i) chained = chained && g.tryAddEdge(i * 64, (i + 1) * 64) == EDGE_OK;
    CHECK(chained);
    CHECK(g.edgeCount() == n - 1);

    CHECK(g.bfsUnlocks(0, out));
    CHECK(out.count == n - 1);
    bool depthsRight = true;
    for (int i = 0; i < out.count; ++i) {
        depthsRight = depthsRight && out.ids[i] == (i + 1) * 64 && out.depth[i] == i + 1;
    }
    CHECK(depthsRight);
    CHECK(g.countUnlocked(0) == n - 1);
    CHECK(g.countUnlocked(-5) == 0);  // an isolated negative id
}

// A very long chain: an iterative DFS must not overflow the call stack.
static void test_long_chain_no_recursion() {
    const int n = 50000;
    Graph g;
    IdList out;
    addVertices(g, 1, n);
    bool chained = true;
    for (int i = 1; i < n; ++i) chained = chained && g.tryAddEdge(i, i + 1) == EDGE_OK;
    CHECK(chained);

    CHECK(g.dfsUnlocks(1, out));
    CHECK(out.count == n - 1);
    CHECK(out.ids[0] == 2 && out.ids[n - 2] == n);
    CHECK(out.depth[n - 2] == n - 1);

    CHECK(g.dfsPrereqs(n, out));
    CHECK(out.count == n - 1);
    CHECK(out.ids[n - 2] == 1);

    CHECK(g.topoOrder(out));
    CHECK(out.count == n && out.depth[n - 1] == n - 1);
}

static void test_edge_result_text() {
    CHECK(edgeResultText(EDGE_OK)[0] != '\0');
    CHECK(edgeResultText(EDGE_UNKNOWN_PREREQ)[0] != '\0');
    CHECK(edgeResultText(EDGE_UNKNOWN_COURSE)[0] != '\0');
    CHECK(edgeResultText(EDGE_SELF_LOOP)[0] != '\0');
    CHECK(edgeResultText(EDGE_DUPLICATE)[0] != '\0');
}

// =============================================================================
// Data tests: the real dataset against the independently computed answers
// =============================================================================

static int indexOfId(int id) {
    for (int i = 0; i < kExpectedCourseCount; ++i) {
        if (kCourseIds[i] == id) return i;
    }
    return -1;
}

static void test_dataset_loads_cleanly() {
    Graph g;
    Dataset d;
    loadDataset(g, d);
    CHECK(d.opened);
    CHECK(d.badRows == 0);
    CHECK(d.n == kExpectedCourseCount);
    CHECK(d.edgeRows == kExpectedEdgeCount);
    CHECK(d.edgesRejected == 0);
    CHECK(g.vertexCount() == kExpectedCourseCount);
    CHECK(g.edgeCount() == kExpectedEdgeCount);
    CHECK(!g.hasCycle());
    bool sameOrder = d.n == kExpectedCourseCount;
    for (int i = 0; sameOrder && i < d.n; ++i) sameOrder = d.ids[i] == kCourseIds[i];
    CHECK(sameOrder);
}

static void test_dataset_calculus_bfs_by_hand() {
    // Traced on paper before running anything:
    //   level 1: 9 12 14             (direct: Linear Algebra, Probability, Multivariable)
    //   level 2: 20 21 26 28 | 19 31 | -   (from 9, from 12, from 14)
    //   level 3: 27 32 34 | 33 | 38 | 24 37 | -
    //   level 4: 36
    const int ids[] = {9, 12, 14, 20, 21, 26, 28, 19, 31, 27, 32, 34, 33, 38, 24, 37, 36};
    const int depth[] = {1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 4};
    Graph g;
    Dataset d;
    IdList out;
    loadDataset(g, d);
    CHECK(g.bfsUnlocks(3, out));
    CHECK(idsAndDepthsAre(out, ids, depth, 17));
}

static void test_dataset_calculus_matches_oracle() {
    Graph g;
    Dataset d;
    IdList out;
    loadDataset(g, d);
    CHECK(g.bfsUnlocks(3, out));
    CHECK(idsAndDepthsAre(out, kUnlockBfsIds_3, kUnlockBfsDepth_3, kUnlockBfsLen_3));
    CHECK(g.dfsUnlocks(3, out));
    CHECK(idsAre(out, kUnlockDfsIds_3, kUnlockBfsLen_3));
}

static void test_dataset_data_structures() {
    Graph g;
    Dataset d;
    IdList out;
    loadDataset(g, d);
    CHECK(g.bfsUnlocks(5, out));
    CHECK(idsAndDepthsAre(out, kUnlockBfsIds_5, kUnlockBfsDepth_5, kUnlockBfsLen_5));
    CHECK(g.dfsUnlocks(5, out));
    CHECK(idsAre(out, kUnlockDfsIds_5, kUnlockBfsLen_5));
}

static void test_dataset_prereqs_of_robotics() {
    Graph g;
    Dataset d;
    IdList out;
    loadDataset(g, d);
    CHECK(g.bfsPrereqs(38, out));
    CHECK(idsAndDepthsAre(out, kPrereqBfsIds_38, kPrereqBfsDepth_38, kPrereqBfsLen_38));
    CHECK(g.dfsPrereqs(38, out));
    CHECK(idsAre(out, kPrereqDfsIds_38, kPrereqBfsLen_38));
}

static void test_dataset_all_counts() {
    Graph g;
    Dataset d;
    loadDataset(g, d);
    bool transitiveOk = true;
    bool directOk = true;
    int sumOut = 0;
    int sumIn = 0;
    for (int i = 0; i < kExpectedCourseCount; ++i) {
        transitiveOk = transitiveOk && g.countUnlocked(kCourseIds[i]) == kTransitiveDependents[i];
        directOk = directOk && g.directDependents(kCourseIds[i]) == kDirectDependents[i];
        sumOut += g.directDependents(kCourseIds[i]);
        sumIn += g.directPrereqs(kCourseIds[i]);
    }
    CHECK(transitiveOk);
    CHECK(directOk);
    CHECK(sumOut == kExpectedEdgeCount);  // every edge leaves exactly one course ...
    CHECK(sumIn == kExpectedEdgeCount);   // ... and enters exactly one
}

static void test_dataset_bfs_and_dfs_reach_same_courses() {
    Graph g;
    Dataset d;
    IdList b;
    IdList f;
    loadDataset(g, d);
    bool forwardOk = true;
    bool backwardOk = true;
    for (int i = 0; i < kExpectedCourseCount; ++i) {
        int id = kCourseIds[i];
        forwardOk = forwardOk && g.bfsUnlocks(id, b) && g.dfsUnlocks(id, f) && sameSet(b, f) &&
                    !listContains(b, id) && !listContains(f, id);
        backwardOk = backwardOk && g.bfsPrereqs(id, b) && g.dfsPrereqs(id, f) && sameSet(b, f) &&
                     !listContains(b, id) && !listContains(f, id);
    }
    CHECK(forwardOk);
    CHECK(backwardOk);
}

static void test_dataset_topological_order() {
    Graph g;
    Dataset d;
    IdList out;
    loadDataset(g, d);
    CHECK(g.topoOrder(out));
    CHECK(out.count == kExpectedCourseCount);

    int pos[128];
    for (int i = 0; i < 128; ++i) pos[i] = -1;
    bool idsSmall = true;
    for (int i = 0; i < out.count; ++i) {
        idsSmall = idsSmall && out.ids[i] >= 0 && out.ids[i] < 128;
        if (out.ids[i] >= 0 && out.ids[i] < 128) pos[out.ids[i]] = i;
    }
    CHECK(idsSmall);

    bool everyEdgeForward = true;
    for (int e = 0; e < d.edgeRows; ++e) {
        everyEdgeForward = everyEdgeForward && pos[d.edgeFrom[e]] >= 0 && pos[d.edgeTo[e]] >= 0 &&
                           pos[d.edgeFrom[e]] < pos[d.edgeTo[e]];
    }
    CHECK(everyEdgeForward);

    bool levelsOk = true;
    for (int i = 0; i < out.count; ++i) {
        int k = indexOfId(out.ids[i]);
        levelsOk = levelsOk && k >= 0 && out.depth[i] == kLongestChain[k];
    }
    CHECK(levelsOk);
}

static void test_dataset_isolated_courses() {
    // Applied Physics (6), Islamic Studies (8) and Pakistan Studies (15) have no edges.
    const int isolated[] = {6, 8, 15};
    Graph g;
    Dataset d;
    IdList out;
    loadDataset(g, d);
    for (int i = 0; i < 3; ++i) {
        CHECK(g.directDependents(isolated[i]) == 0);
        CHECK(g.directPrereqs(isolated[i]) == 0);
        CHECK(g.bfsUnlocks(isolated[i], out) && out.count == 0);
        CHECK(g.bfsPrereqs(isolated[i], out) && out.count == 0);
    }
}

static void test_dataset_rejects_bad_edges() {
    Graph g;
    Dataset d;
    loadDataset(g, d);
    CHECK(g.tryAddEdge(1, 2) == EDGE_DUPLICATE);       // already in edges.csv
    CHECK(g.tryAddEdge(1, 999) == EDGE_UNKNOWN_COURSE);
    CHECK(g.tryAddEdge(999, 1) == EDGE_UNKNOWN_PREREQ);
    CHECK(g.tryAddEdge(5, 5) == EDGE_SELF_LOOP);
    CHECK(g.edgeCount() == kExpectedEdgeCount);
    // closing the loop 5 -> 2 would create a cycle; the graph must stay usable
    IdList out;
    CHECK(g.tryAddEdge(5, 2) == EDGE_OK);
    CHECK(g.hasCycle());
    CHECK(g.bfsUnlocks(2, out) && !listContains(out, 2) && listContains(out, 5));
    CHECK(g.countUnlocked(2) == g.countUnlocked(5));  // 2 and 5 now lead to the same set
    CHECK(!g.topoOrder(out) && out.count == 0);
}

// ---- the small fixtures in data/fixtures (documented in its README) ----

static void test_fixture_empty_and_single() {
    Graph g;
    Dataset d;
    loadDataset(g, d, "fixtures/empty_records.csv", "fixtures/empty_edges.csv");
    CHECK(d.opened && d.n == 0 && d.badRows == 0 && d.edgeRows == 0);
    CHECK(g.vertexCount() == 0 && g.edgeCount() == 0 && !g.hasVertex(1));

    Graph one;
    Dataset d1;
    IdList out;
    loadDataset(one, d1, "fixtures/single_records.csv", "fixtures/empty_edges.csv");
    CHECK(d1.opened && d1.n == 1 && d1.badRows == 0);
    CHECK(one.vertexCount() == 1 && one.hasVertex(1));
    CHECK(one.bfsUnlocks(1, out) && out.count == 0);
}

static void test_fixture_duplicate_id() {
    Graph g;
    Dataset d;
    loadDataset(g, d, "fixtures/duplicate_id_records.csv", "fixtures/empty_edges.csv");
    CHECK(d.opened);
    CHECK(d.n == 3 && d.badRows == 1);
    CHECK(g.vertexCount() == 3);
}

static void test_fixture_dangling_edges() {
    Graph g;
    Dataset d;
    loadDataset(g, d, "fixtures/small_records.csv", "fixtures/dangling_edges.csv");
    CHECK(d.edgeRows == 4 && d.edgesRejected == 2);
    CHECK(g.edgeCount() == 2);
    CHECK(g.hasEdge(1, 2) && g.hasEdge(3, 4));
    CHECK(g.tryAddEdge(2, 99) == EDGE_UNKNOWN_COURSE);
    CHECK(g.tryAddEdge(98, 3) == EDGE_UNKNOWN_PREREQ);
}

static void test_fixture_cycle() {
    Graph g;
    Dataset d;
    IdList out;
    loadDataset(g, d, "fixtures/small_records.csv", "fixtures/cycle_edges.csv");
    CHECK(d.edgeRows == 4 && d.edgesRejected == 0);
    CHECK(g.hasCycle());
    const int ids[] = {2, 3, 4};
    CHECK(g.bfsUnlocks(1, out) && idsAre(out, ids, 3));
    CHECK(g.dfsUnlocks(1, out) && idsAre(out, ids, 3));
    CHECK(g.countUnlocked(1) == 3);
}

static void test_fixture_repeated_edge_and_self_loop() {
    Graph g;
    Dataset d;
    loadDataset(g, d, "fixtures/small_records.csv", "fixtures/loops_edges.csv");
    CHECK(d.edgeRows == 3 && d.edgesRejected == 2);
    CHECK(g.edgeCount() == 1 && g.hasEdge(1, 2));
}

// The expected-answer tables must agree with themselves, otherwise a wrong
// table could make a wrong ranking look right.
static void test_expected_tables_are_consistent() {
    bool permutation = true;
    bool sortedByTransitive = true;
    bool tiesStableTransitive = true;
    bool sortedByDirect = true;
    bool tiesStableDirect = true;
    for (int r = 0; r < kExpectedCourseCount; ++r) {
        int a = indexOfId(kRankByTransitive[r]);
        int b = indexOfId(kRankByDirect[r]);
        permutation = permutation && a >= 0 && b >= 0;
        if (r + 1 < kExpectedCourseCount) {
            int a2 = indexOfId(kRankByTransitive[r + 1]);
            int b2 = indexOfId(kRankByDirect[r + 1]);
            if (a >= 0 && a2 >= 0) {
                sortedByTransitive = sortedByTransitive && kTransitiveDependents[a] >= kTransitiveDependents[a2];
                if (kTransitiveDependents[a] == kTransitiveDependents[a2]) {
                    tiesStableTransitive = tiesStableTransitive && a < a2;
                }
            }
            if (b >= 0 && b2 >= 0) {
                sortedByDirect = sortedByDirect && kDirectDependents[b] >= kDirectDependents[b2];
                if (kDirectDependents[b] == kDirectDependents[b2]) {
                    tiesStableDirect = tiesStableDirect && b < b2;
                }
            }
        }
    }
    CHECK(permutation);
    CHECK(sortedByTransitive);
    CHECK(tiesStableTransitive);
    CHECK(sortedByDirect);
    CHECK(tiesStableDirect);
    // spot check against the hand-derived top of the ranking
    CHECK(kRankByTransitive[0] == 1 && kTransitiveDependents[indexOfId(1)] == 22);
    CHECK(kRankByTransitive[4] == 3 && kTransitiveDependents[indexOfId(3)] == 17);
}

// =============================================================================

struct TestCase {
    const char* name;
    void (*run)();
};

int main(int argc, char** argv) {
    if (argc > 1) g_dataDir = argv[1];

    static const TestCase tests[] = {
        {"empty graph", test_empty_graph},
        {"single vertex", test_single_vertex},
        {"duplicate vertex rejected", test_duplicate_vertex_rejected},
        {"edge validation", test_edge_validation},
        {"addEdge returns a plain bool", test_add_edge_returns_plain_bool},
        {"constructor size hint", test_constructor_size_hint},
        {"diamond: BFS and DFS", test_diamond_bfs_dfs},
        {"prerequisite traversals", test_prereq_traversals},
        {"cycle: traversals terminate", test_cycle_is_safe},
        {"cycle with a tail", test_cycle_with_tail},
        {"redundant edge counts once", test_redundant_edge_counts_once},
        {"disconnected components", test_disconnected_components},
        {"unknown start id", test_unknown_start},
        {"topological order (small)", test_topo_order_small},
        {"IdList can be reused", test_reuse_of_idlist},
        {"table growth and collisions", test_growth_and_collisions},
        {"long chain, no recursion", test_long_chain_no_recursion},
        {"edge result text", test_edge_result_text},
        {"expected tables are consistent", test_expected_tables_are_consistent},
        {"dataset loads cleanly", test_dataset_loads_cleanly},
        {"dataset: Calculus I BFS (by hand)", test_dataset_calculus_bfs_by_hand},
        {"dataset: Calculus I vs oracle", test_dataset_calculus_matches_oracle},
        {"dataset: Data Structures vs oracle", test_dataset_data_structures},
        {"dataset: prerequisites of Robotics", test_dataset_prereqs_of_robotics},
        {"dataset: all dependent counts", test_dataset_all_counts},
        {"dataset: BFS and DFS reach the same set", test_dataset_bfs_and_dfs_reach_same_courses},
        {"dataset: topological order and levels", test_dataset_topological_order},
        {"dataset: isolated courses", test_dataset_isolated_courses},
        {"dataset: bad edges and a forced cycle", test_dataset_rejects_bad_edges},
        {"fixtures: empty and single record", test_fixture_empty_and_single},
        {"fixtures: duplicate course id", test_fixture_duplicate_id},
        {"fixtures: dangling edges", test_fixture_dangling_edges},
        {"fixtures: cycle", test_fixture_cycle},
        {"fixtures: repeated edge and self loop", test_fixture_repeated_edge_and_self_loop},
    };
    const int total = static_cast<int>(sizeof tests / sizeof tests[0]);

    int failedTests = 0;
    for (int i = 0; i < total; ++i) {
        int before = g_failures;
        tests[i].run();
        bool ok = (g_failures == before);
        if (!ok) ++failedTests;
        std::printf("[%s] %s\n", ok ? "PASS" : "FAIL", tests[i].name);
    }
    std::printf("\n%d tests, %d failed, %d checks, %d failed checks\n", total, failedTests, g_checks,
                g_failures);
    return g_failures == 0 ? 0 : 1;
}
