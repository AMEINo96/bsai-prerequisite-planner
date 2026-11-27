#include "graph.h"

Graph::Graph(int max_vertices)
    : vertex_ids_(nullptr),
      adj_lists_(nullptr),
      max_vertices_(max_vertices > 0 ? max_vertices : 128),
      vertex_count_(0) {
    vertex_ids_ = new int[max_vertices_];
    adj_lists_ = new AdjNode*[max_vertices_];
    for (int i = 0; i < max_vertices_; ++i) {
        vertex_ids_[i] = -1;
        adj_lists_[i] = nullptr;
    }
}

Graph::~Graph() {
    clear();
    delete[] vertex_ids_;
    delete[] adj_lists_;
    vertex_ids_ = nullptr;
    adj_lists_ = nullptr;
}

int Graph::indexOf(int course_id) const {
    for (int i = 0; i < vertex_count_; ++i) {
        if (vertex_ids_[i] == course_id) {
            return i;
        }
    }
    return -1;
}

bool Graph::addVertex(int course_id) {
    // TODO (Role 4): Register vertex if not already present and capacity allows
    (void)course_id;
    return false;
}

bool Graph::addEdge(int prereq_id, int course_id) {
    // TODO (Role 4): Add directed edge prereq_id -> course_id
    (void)prereq_id;
    (void)course_id;
    return false;
}

int Graph::getUnlockedBFS(int start_id, int* out_ids, int max_out) const {
    // TODO (Role 4): Cycle-safe BFS starting at start_id
    (void)start_id;
    (void)out_ids;
    (void)max_out;
    return 0;
}

int Graph::countUnlocked(int course_id) const {
    // TODO (Role 4): Cycle-safe reachability count for course_id
    (void)course_id;
    return 0;
}

int Graph::vertexCount() const {
    return vertex_count_;
}

void Graph::clear() {
    for (int i = 0; i < vertex_count_; ++i) {
        AdjNode* curr = adj_lists_[i];
        while (curr != nullptr) {
            AdjNode* next = curr->next;
            delete curr;
            curr = next;
        }
        adj_lists_[i] = nullptr;
        vertex_ids_[i] = -1;
    }
    vertex_count_ = 0;
}
