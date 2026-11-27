#include "csv_loader.h"
#include "hash_table.h"
#include "graph.h"

int loadRecordsCSV(const std::string& filepath, LinkedList& list, HashTable* index) {
    // TODO (Role 1): Open filepath, parse id,code,title,credit_hours,semester,
    // reject duplicate IDs, insert into list and optional HashTable index.
    (void)filepath;
    (void)list;
    (void)index;
    return 0;
}

int loadEdgesCSV(const std::string& filepath, const HashTable& index, Graph& graph) {
    // TODO (Role 2): Open filepath, parse prereq_id,course_id,
    // validate both IDs exist in HashTable, add edge to Graph.
    (void)filepath;
    (void)index;
    (void)graph;
    return 0;
}
