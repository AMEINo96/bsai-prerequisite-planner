#include <cassert>
#include <iostream>
#include "linked_list.h"
#include "hash_table.h"

#include "csv_loader.h"
#include "graph.h"
#include "merge_sort.h"

static void testEmptyDataset() {
    LinkedList list;
    HashTable index;
    Graph graph;
    assert(loadRecordsCSV("data/fixtures/empty_records.csv", list, &index) == 0);
    addAllVertices(list, graph);
    assert(loadEdgesCSV("data/fixtures/empty_edges.csv", index, graph) == 0);
    assert(list.isEmpty() && index.size() == 0 && graph.vertexCount() == 0);
    assert(index.findById(1) == nullptr);
    IdList result;
    assert(!graph.bfsUnlocks(1, result) && result.count == 0);
    int count = -1;
    ListNode** ranked = rankCourses(list, graph, count);
    assert(ranked == nullptr && count == 0);
    delete[] ranked;
}

static void testSingleRecord() {
    LinkedList list;
    HashTable index;
    Graph graph;
    assert(loadRecordsCSV("data/fixtures/single_records.csv", list, &index) == 1);
    addAllVertices(list, graph);
    assert(loadEdgesCSV("data/fixtures/empty_edges.csv", index, graph) == 0);
    assert(list.size() == 1 && index.size() == 1 && graph.vertexCount() == 1);
    assert(index.findById(1) == list.getHead());
    IdList result;
    assert(graph.bfsUnlocks(1, result) && result.count == 0);
    int count = 0;
    ListNode** ranked = rankCourses(list, graph, count);
    assert(count == 1 && ranked[0] == list.getHead());
    assert(ranked[0]->data.unlocked_count == 0);
    delete[] ranked;
}

static void testDuplicateIdRejected() {
    LinkedList list;
    HashTable index;
    assert(loadRecordsCSV("data/fixtures/duplicate_id_records.csv", list, &index) == 3);
    assert(list.size() == 3 && index.size() == 3);
    ListNode* original = index.findById(2);
    assert(original != nullptr && original->data.code == "CS102");
    assert(!index.insert(2, list.findById(1)));
    assert(index.size() == 3 && index.findById(2) == original);
}

static void testMissingId() {
    LinkedList list;
    HashTable index;
    assert(loadRecordsCSV("data/fixtures/single_records.csv", list, &index) == 1);
    assert(list.findById(99) == nullptr && index.findById(99) == nullptr);
    assert(index.findById(-1) == nullptr);
    assert(index.findById(1) == list.getHead());
}

static void testForcedCollision() {
    LinkedList list;
    HashTable index(1); // All keys occupy the same bucket.
    ListNode* nodes[3];
    for (int i = 0; i < 3; ++i) {
        nodes[i] = list.insert(Record(i + 1, "TEST", "Collision course", 3, 1));
        assert(nodes[i] != nullptr && index.insert(i + 1, nodes[i]));
    }
    for (int i = 0; i < 3; ++i) assert(index.findById(i + 1) == nodes[i]);
    assert(index.findById(4) == nullptr);
    assert(!index.insert(2, nodes[0]) && index.size() == 3);
    index.clear();
    assert(index.size() == 0 && list.size() == 3);
    assert(list.findById(2) == nodes[1]); // Index never owns the records.
}

int main() {
    testEmptyDataset();
    testSingleRecord();
    testDuplicateIdRejected();
    testMissingId();
    testForcedCollision();
    std::cout << "[test_edge_cases] All 5 required edge cases passed.\n";
    return 0;
}
