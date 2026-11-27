#ifndef GRAPH_H
#define GRAPH_H

#include "linked_list.h"

/**
 * @brief Adjacency list node representing a directed edge (prereq -> course).
 */
struct AdjNode {
    int dest_id;
    AdjNode* next;

    explicit AdjNode(int id) : dest_id(id), next(nullptr) {}
};

/**
 * @brief Component 3: Directed prerequisite graph with BFS/DFS reachability.
 *
 * Owned by Role 4 (Graph and data). No STL containers allowed.
 */
class Graph {
public:
    explicit Graph(int max_vertices = 128);
    ~Graph();

    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    /**
     * @brief Registers a course vertex ID in the graph.
     */
    bool addVertex(int course_id);

    /**
     * @brief Adds a directed edge: prereq_id -> course_id.
     */
    bool addEdge(int prereq_id, int course_id);

    /**
     * @brief Computes all courses unlocked by start_id using BFS (cycle-safe).
     * @param start_id Prerequisite course ID.
     * @param out_ids Caller-allocated array to store unlocked course IDs.
     * @param max_out Capacity of out_ids.
     * @return Number of unlocked courses written to out_ids.
     */
    int getUnlockedBFS(int start_id, int* out_ids, int max_out) const;

    /**
     * @brief Computes how many distinct courses depend on course_id (cycle-safe DFS/BFS).
     */
    int countUnlocked(int course_id) const;

    int vertexCount() const;
    void clear();

private:
    int* vertex_ids_;
    AdjNode** adj_lists_;
    int max_vertices_;
    int vertex_count_;

    int indexOf(int course_id) const;
};

#endif // GRAPH_H
