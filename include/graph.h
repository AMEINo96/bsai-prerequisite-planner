// Component 3: prerequisite network (Role 4).
//
// A directed graph where the edge  prereq -> course  means "prereq must be
// passed before course". Vertices are identified by the course id from
// records.csv. Raw pointers and manual memory only: no STL containers.
//
// Graph only knows integer ids, so it does not depend on the Record struct,
// the linked list or the hash table. main.cpp looks titles up through the hash
// table when it prints a result.
//
// Conventions
//   * Adjacency lists keep insertion order, so results follow edges.csv order.
//   * Every traversal marks vertices as visited, so it always terminates, even
//     if the data contains a cycle.
//   * A traversal never lists its own start course, even when a cycle leads
//     back to it.
//   * "Unlocks" follows edges forward; "prereqs" follows them backward.
#ifndef GRAPH_H
#define GRAPH_H

struct EdgeNode {
    int to;         // vertex INDEX of the other end (not the course id)
    EdgeNode* next;
};

// Output of a traversal. Owns its two arrays; the Graph fills them.
//   ids[i]   course id of the i-th visited course (start excluded)
//   depth[i] BFS: fewest hops from the start (shortest prerequisite chain)
//            DFS: depth in the DFS tree
//            topoOrder: longest prerequisite chain ending here (0 = none)
class IdList {
public:
    IdList();
    ~IdList();
    IdList(const IdList&) = delete;
    IdList& operator=(const IdList&) = delete;

    void reserve(int capacity);  // frees old arrays, allocates new ones, count = 0

    int* ids;
    int* depth;
    int count;
};

enum EdgeResult {
    EDGE_OK = 0,
    EDGE_UNKNOWN_PREREQ,   // prereq id is not a vertex (checked first)
    EDGE_UNKNOWN_COURSE,   // course id is not a vertex
    EDGE_SELF_LOOP,        // a course cannot be its own prerequisite
    EDGE_DUPLICATE         // this exact edge already exists
};

const char* edgeResultText(EdgeResult r);

class Graph {
public:
    // expectedVertices is only a size hint (0 or negative = no hint); the graph
    // still grows as needed, so a wrong hint is harmless.
    explicit Graph(int expectedVertices = 0);
    ~Graph();
    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    // ---- building ----
    bool addVertex(int id);                           // true if added, false if id already present
    bool addEdge(int prereqId, int courseId);         // true if added, false if refused (nothing changes)
    // Same as addEdge but says why an edge was refused. Note EDGE_OK is 0, so
    // never test its result with `!`; compare it with EDGE_OK instead.
    EdgeResult tryAddEdge(int prereqId, int courseId);

    // ---- basic queries ----
    int vertexCount() const { return n_; }
    int edgeCount() const { return m_; }
    bool hasVertex(int id) const;
    bool hasEdge(int prereqId, int courseId) const;
    int idAt(int index) const;                // id of the index-th vertex added, -1 if out of range
    int directDependents(int id) const;       // courses listing id as a prerequisite, -1 if unknown id
    int directPrereqs(int id) const;          // prerequisites listed by id, -1 if unknown id

    // ---- traversals: return false (and out.count = 0) if startId is unknown ----
    bool bfsUnlocks(int startId, IdList& out) const;  // everything startId leads to
    bool dfsUnlocks(int startId, IdList& out) const;
    bool bfsPrereqs(int startId, IdList& out) const;  // everything needed before startId
    bool dfsPrereqs(int startId, IdList& out) const;

    // Number of courses startId unlocks, directly or indirectly (the start
    // itself is not counted). -1 if unknown id. This is the ranking metric.
    int countUnlocked(int id) const;

    // ---- structure ----
    bool hasCycle() const;
    // Every course after all its prerequisites (Kahn). Returns false and leaves
    // out.count = 0 if the graph has a cycle.
    bool topoOrder(IdList& out) const;

private:
    struct Vertex {
        int id;
        EdgeNode* outHead;
        EdgeNode* outTail;
        EdgeNode* inHead;
        EdgeNode* inTail;
        int outDeg;
        int inDeg;
    };

    int find(int id) const;               // vertex index or -1
    void tablePut(int index);
    void growTable();
    void growVertices();
    bool traverse(int startId, bool forward, bool depthFirst, IdList& out) const;
    int kahn(int* order, int* level) const;  // vertices placed in order[]; < n_ means cycle

    Vertex* v_;
    int n_;
    int cap_;
    int m_;
    int hint_;        // expected vertex count given to the constructor
    int* table_;      // open-addressing id -> vertex index, -1 = empty slot
    int tableCap_;    // power of two, kept at least twice the vertex count
};

#endif
