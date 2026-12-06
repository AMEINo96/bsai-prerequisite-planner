#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include "hash_table.h"
#include "linked_list.h"
#include "graph.h"
#include "csv_loader.h"

// Role 2 (Validation & Lookup): unit tests for HashTable and the edges loader.

static const char* TEMP_FILE = "test_hash_table_tmp.csv";

static void writeTempFile(const char* contents) {
    std::ofstream out(TEMP_FILE, std::ios::binary);
    assert(out.is_open());
    out << contents;
}

// Builds a list + index holding courses with IDs 1..n (same nodes in both).
static void fillCourses(LinkedList& list, HashTable& table, int n) {
    for (int id = 1; id <= n; ++id) {
        ListNode* node = list.insert(Record(id, "TEST", "Course", 3, 1));
        assert(node != nullptr);
        assert(table.insert(id, node));
    }
}

// The Graph class belongs to Role 4. If its addEdge is not implemented yet,
// the tests that need a working graph are skipped instead of failing.
static bool graphIsReady() {
    Graph probe(4);
    probe.addVertex(1);
    probe.addVertex(2);
    return probe.addEdge(1, 2);
}

// ---------- HashTable tests ----------

static void testInsertAndFind() {
    LinkedList list;
    HashTable table(11);
    ListNode* a = list.insert(Record(5, "CS101", "Intro", 3, 1));
    ListNode* b = list.insert(Record(7, "CS102", "Next", 4, 2));

    assert(table.insert(5, a));
    assert(table.insert(7, b));
    assert(table.size() == 2);

    assert(table.findById(5) == a); // same node, not a copy
    assert(table.findById(7) == b);
    assert(table.findById(5)->data.code == "CS101");
}

static void testMissingId() {
    LinkedList list;
    HashTable table(11);
    assert(table.findById(1) == nullptr); // empty table
    fillCourses(list, table, 3);
    assert(table.findById(99) == nullptr);
    assert(table.findById(0) == nullptr);
    assert(table.findById(-4) == nullptr); // negative IDs must not index out of range
}

static void testDuplicateAndNullRejected() {
    LinkedList list;
    HashTable table(11);
    ListNode* a = list.insert(Record(5, "CS101", "Intro", 3, 1));
    ListNode* b = list.insert(Record(6, "CS102", "Other", 3, 1));

    assert(table.insert(5, a));
    assert(!table.insert(5, b));      // duplicate key rejected
    assert(table.findById(5) == a);   // original entry untouched
    assert(table.size() == 1);

    assert(!table.insert(9, nullptr)); // null node rejected
    assert(table.findById(9) == nullptr);
    assert(table.size() == 1);
}

static void testCollisionChaining() {
    // Capacity 11: IDs 1, 12, 23 and 34 all land in bucket 1.
    LinkedList list;
    HashTable table(11);
    int ids[4] = {1, 12, 23, 34};
    ListNode* nodes[4];
    for (int i = 0; i < 4; ++i) {
        nodes[i] = list.insert(Record(ids[i], "TEST", "Collide", 3, 1));
        assert(table.insert(ids[i], nodes[i]));
    }
    assert(table.size() == 4);
    for (int i = 0; i < 4; ++i) {
        assert(table.findById(ids[i]) == nodes[i]); // every chained entry is found
    }
    assert(table.findById(45) == nullptr);          // same bucket, not present
    assert(!table.insert(23, nodes[0]));            // duplicate inside a chain
}

static void testClearAndReuse() {
    LinkedList list;
    HashTable table(7);
    fillCourses(list, table, 20); // more entries than buckets
    assert(table.size() == 20);

    table.clear();
    assert(table.size() == 0);
    assert(table.findById(3) == nullptr);

    ListNode* again = list.findById(3);
    assert(table.insert(3, again)); // usable again after clear
    assert(table.findById(3) == again);
}

static void testDefaultAndInvalidCapacity() {
    HashTable defaulted;
    assert(defaulted.capacity() == 101);
    HashTable bad(0);
    assert(bad.capacity() == 101);
    HashTable negative(-5);
    assert(negative.capacity() == 101);
}

// ---------- Edges loader tests ----------

static void testEdgesMissingFile() {
    LinkedList list;
    HashTable table(11);
    Graph graph(16);
    assert(loadEdgesCSV("no_such_edges_file.csv", table, graph) == -1);
}

static void testEdgesAllInvalidRejected() {
    LinkedList list;
    HashTable table(11);
    fillCourses(list, table, 3);
    Graph graph(16);

    writeTempFile(
        "prereq_id,course_id\n"
        "1,99\n"       // unknown course
        "99,2\n"       // unknown prerequisite
        "2,2\n"        // self prerequisite
        "abc,2\n"      // not a number
        "1\n"          // too few fields
        "1,2,3\n"      // too many fields
        "1,\n"         // empty field
        ",2\n");       // empty field
    assert(loadEdgesCSV(TEMP_FILE, table, graph) == 0);
}

static void testEdgesHeaderOnlyAndEmpty() {
    LinkedList list;
    HashTable table(11);
    fillCourses(list, table, 3);
    Graph graph(16);

    writeTempFile("prereq_id,course_id\n");
    assert(loadEdgesCSV(TEMP_FILE, table, graph) == 0);

    writeTempFile("");
    assert(loadEdgesCSV(TEMP_FILE, table, graph) == 0);
}

static void testEdgesValidAndMixed() {
    if (!graphIsReady()) {
        std::cout << "  [skipped] testEdgesValidAndMixed: Graph::addEdge not implemented yet\n";
        return;
    }
    LinkedList list;
    HashTable table(11);
    fillCourses(list, table, 4);
    Graph graph(16);

    // Windows line endings, blank lines, spaces, a duplicate and bad rows.
    writeTempFile(
        "prereq_id,course_id\r\n"
        "1,2\r\n"
        "\r\n"
        " 2 , 3 \r\n"
        "1,2\r\n"      // duplicate
        "3,77\r\n"     // unknown course
        "2,4\r\n");
    assert(loadEdgesCSV(TEMP_FILE, table, graph) == 3);
}

static void testEdgesNoHeaderAndBom() {
    if (!graphIsReady()) {
        std::cout << "  [skipped] testEdgesNoHeaderAndBom: Graph::addEdge not implemented yet\n";
        return;
    }
    LinkedList list;
    HashTable table(11);
    fillCourses(list, table, 3);
    Graph graph(16);

    writeTempFile("\xEF\xBB\xBF" "prereq_id,course_id\n1,2\n2,3\n");
    assert(loadEdgesCSV(TEMP_FILE, table, graph) == 2);

    Graph graph2(16);
    writeTempFile("1,2\n2,3");   // no header, no trailing newline
    assert(loadEdgesCSV(TEMP_FILE, table, graph2) == 2);
}

static void testAddAllVertices() {
    Graph probe(4);
    if (!probe.addVertex(1)) {
        std::cout << "  [skipped] testAddAllVertices: Graph::addVertex not implemented yet\n";
        return;
    }
    LinkedList list;
    HashTable table(11);
    fillCourses(list, table, 5); // courses 1..5
    Graph graph(16);

    addAllVertices(list, graph);
    assert(graph.vertexCount() == 5);

    // Courses with no edges must still exist, and calling it twice adds nothing new.
    writeTempFile("prereq_id,course_id\n1,2\n");
    loadEdgesCSV(TEMP_FILE, table, graph);
    addAllVertices(list, graph);
    assert(graph.vertexCount() == 5);

    LinkedList empty;
    Graph emptyGraph(4);
    addAllVertices(empty, emptyGraph); // empty list is safe
    assert(emptyGraph.vertexCount() == 0);
}

int main() {
    testInsertAndFind();
    testMissingId();
    testDuplicateAndNullRejected();
    testCollisionChaining();
    testClearAndReuse();
    testDefaultAndInvalidCapacity();

    testEdgesMissingFile();
    testEdgesAllInvalidRejected();
    testEdgesHeaderOnlyAndEmpty();
    testEdgesValidAndMixed();
    testEdgesNoHeaderAndBom();
    testAddAllVertices();

    std::remove(TEMP_FILE);
    std::cout << "[test_hash_table] All tests passed.\n";
    return 0;
}
