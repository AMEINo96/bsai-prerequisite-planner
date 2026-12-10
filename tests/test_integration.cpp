#include <cassert>
#include <iostream>
#include "linked_list.h"
#include "hash_table.h"
#include "graph.h"
#include "merge_sort.h"
#include "csv_loader.h"

#include "expected_answers.h"

static void testRealDataset() {
    LinkedList list;
    HashTable index;
    Graph graph;
    assert(loadRecordsCSV("data/records.csv", list, &index) == kExpectedCourseCount);
    addAllVertices(list, graph);
    assert(loadEdgesCSV("data/edges.csv", index, graph) == kExpectedEdgeCount);
    assert(index.size() == list.size() && graph.vertexCount() == list.size());
    assert(graph.edgeCount() == kExpectedEdgeCount && !graph.hasCycle());
    ListNode* current = list.getHead();
    for (int i = 0; i < kExpectedCourseCount; ++i) {
        assert(current != nullptr && current->data.id == kCourseIds[i]);
        assert(index.findById(current->data.id) == current);
        assert(graph.countUnlocked(current->data.id) == kTransitiveDependents[i]);
        current = current->next;
    }
    assert(current == nullptr);
    IdList result;
    assert(graph.bfsUnlocks(3, result) && result.count == kUnlockBfsLen_3);
    for (int i = 0; i < result.count; ++i) {
        assert(result.ids[i] == kUnlockBfsIds_3[i]);
        assert(result.depth[i] == kUnlockBfsDepth_3[i]);
        assert(index.findById(result.ids[i]) != nullptr);
    }
    assert(graph.bfsUnlocks(5, result) && result.count == kUnlockBfsLen_5);
    for (int i = 0; i < result.count; ++i) assert(result.ids[i] == kUnlockBfsIds_5[i]);
    assert(graph.bfsPrereqs(38, result) && result.count == kPrereqBfsLen_38);
    for (int i = 0; i < result.count; ++i) assert(result.ids[i] == kPrereqBfsIds_38[i]);
    int count = 0;
    ListNode** ranked = rankCourses(list, graph, count);
    assert(count == kExpectedCourseCount);
    for (int i = 0; i < count; ++i) {
        assert(ranked[i]->data.id == kRankByTransitive[i]);
        assert(ranked[i] == index.findById(ranked[i]->data.id));
        assert(ranked[i]->data.unlocked_count == graph.countUnlocked(ranked[i]->data.id));
    }
    delete[] ranked;
    current = list.getHead(); // Sorting must not reorder the shared list.
    for (int i = 0; i < count; ++i) {
        assert(current != nullptr && current->data.id == kCourseIds[i]);
        current = current->next;
    }
    const int isolated[] = {6, 8, 15};
    for (int i = 0; i < 3; ++i) {
        assert(graph.hasVertex(isolated[i]));
        assert(graph.bfsUnlocks(isolated[i], result) && result.count == 0);
        assert(index.findById(isolated[i])->data.unlocked_count == 0);
    }
}

static void testInvalidEdges() {
    LinkedList list;
    HashTable index;
    assert(loadRecordsCSV("data/fixtures/small_records.csv", list, &index) == 4);
    Graph dangling;
    addAllVertices(list, dangling);
    assert(loadEdgesCSV("data/fixtures/dangling_edges.csv", index, dangling) == 2);
    assert(dangling.edgeCount() == 2 && dangling.vertexCount() == 4);
    assert(!dangling.hasVertex(98) && !dangling.hasVertex(99));
    assert(dangling.hasEdge(1, 2) && dangling.hasEdge(3, 4));
    Graph loops;
    addAllVertices(list, loops);
    assert(loadEdgesCSV("data/fixtures/loops_edges.csv", index, loops) == 1);
    assert(loops.edgeCount() == 1 && loops.hasEdge(1, 2));
    assert(!loops.hasEdge(2, 2));
}

static void testCycleSafeIntegration() {
    LinkedList list;
    HashTable index;
    Graph graph;
    assert(loadRecordsCSV("data/fixtures/small_records.csv", list, &index) == 4);
    addAllVertices(list, graph);
    assert(loadEdgesCSV("data/fixtures/cycle_edges.csv", index, graph) == 4);
    assert(graph.hasCycle());
    IdList result;
    assert(graph.bfsUnlocks(1, result) && result.count == 3);
    bool seen[5] = {};
    for (int i = 0; i < result.count; ++i) {
        assert(result.ids[i] >= 2 && result.ids[i] <= 4);
        assert(!seen[result.ids[i]]);
        seen[result.ids[i]] = true;
    }
    assert(!graph.topoOrder(result) && result.count == 0);
    int count = 0;
    ListNode** ranked = rankCourses(list, graph, count);
    assert(count == 4);
    for (int i = 0; i < 3; ++i)
        assert(ranked[i]->data.id == i + 1 && ranked[i]->data.unlocked_count == 3);
    assert(ranked[3]->data.id == 4 && ranked[3]->data.unlocked_count == 0);
    delete[] ranked;
}

int main() {
    testRealDataset();
    testInvalidEdges();
    testCycleSafeIntegration();
    std::cout << "[test_integration] Dataset, invalid-edge and cycle scenarios passed.\n";
    return 0;
}
