#ifndef CSV_LOADER_H
#define CSV_LOADER_H

#include <string>
#include "linked_list.h"

class HashTable;
class Graph;

/**
 * @brief Loads course records from a CSV file into LinkedList (and HashTable).
 *
 * Owned by Role 1 (Storage). Rejects duplicate course IDs.
 * @return Number of valid records loaded, or -1 if the file cannot be opened.
 */
int loadRecordsCSV(const std::string& filepath, LinkedList& list, HashTable* index = nullptr);

/**
 * @brief Loads directed prerequisite edges (prereq_id -> course_id) from CSV.
 *
 * Owned by Role 2 (Validation and lookup).
 * Rejects and reports any edge whose prereq_id or course_id is not in HashTable.
 * @return Number of valid edges loaded, or -1 if the file cannot be opened.
 */
int loadEdgesCSV(const std::string& filepath, const HashTable& index, Graph& graph);

/**
 * @brief Adds every record in the list to the graph as a vertex.
 *
 * Owned by Role 2. Call it after loadRecordsCSV and before loadEdgesCSV so
 * courses that appear in no edge still exist in the graph.
 */
void addAllVertices(const LinkedList& list, Graph& graph);

#endif // CSV_LOADER_H
