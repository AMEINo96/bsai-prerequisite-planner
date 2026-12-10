#include "graph.h"

namespace {

const int kInitialVertexCap = 16;
const int kInitialTableCap = 32;  // must stay a power of two

unsigned mixId(int id) {
    unsigned h = static_cast<unsigned>(id) * 2654435761u;  // Knuth multiplicative hash
    return h ^ (h >> 15);
}

void appendEdge(EdgeNode*& head, EdgeNode*& tail, int to) {
    EdgeNode* e = new EdgeNode;
    e->to = to;
    e->next = nullptr;
    if (tail) {
        tail->next = e;
    } else {
        head = e;
    }
    tail = e;
}

void freeEdges(EdgeNode* e) {
    while (e) {
        EdgeNode* next = e->next;
        delete e;
        e = next;
    }
}

}  // namespace

// ---------------------------------------------------------------- IdList

IdList::IdList() : ids(nullptr), depth(nullptr), count(0) {}

IdList::~IdList() {
    delete[] ids;
    delete[] depth;
}

void IdList::reserve(int capacity) {
    delete[] ids;
    delete[] depth;
    ids = new int[capacity];
    depth = new int[capacity];
    count = 0;
}

const char* edgeResultText(EdgeResult r) {
    switch (r) {
        case EDGE_OK:             return "ok";
        case EDGE_UNKNOWN_PREREQ: return "prerequisite id is not in the records";
        case EDGE_UNKNOWN_COURSE: return "course id is not in the records";
        case EDGE_SELF_LOOP:      return "a course cannot be its own prerequisite";
        case EDGE_DUPLICATE:      return "duplicate edge";
    }
    return "unknown result";
}

// ----------------------------------------------------------------- Graph

Graph::Graph(int expectedVertices)
    : v_(nullptr), n_(0), cap_(0), m_(0), hint_(expectedVertices > 0 ? expectedVertices : 0),
      table_(nullptr), tableCap_(0) {}

Graph::~Graph() {
    for (int i = 0; i < n_; ++i) {
        freeEdges(v_[i].outHead);
        freeEdges(v_[i].inHead);
    }
    delete[] v_;
    delete[] table_;
}

// id -> index lookup. The table is never more than half full, so a probe
// sequence always reaches an empty slot and the loop below always ends.
int Graph::find(int id) const {
    if (tableCap_ == 0) return -1;
    unsigned mask = static_cast<unsigned>(tableCap_ - 1);
    unsigned s = mixId(id) & mask;
    while (table_[s] != -1) {
        if (v_[table_[s]].id == id) return table_[s];
        s = (s + 1) & mask;
    }
    return -1;
}

void Graph::tablePut(int index) {
    unsigned mask = static_cast<unsigned>(tableCap_ - 1);
    unsigned s = mixId(v_[index].id) & mask;
    while (table_[s] != -1) s = (s + 1) & mask;
    table_[s] = index;
}

void Graph::growTable() {
    int newCap = (tableCap_ == 0) ? kInitialTableCap : tableCap_ * 2;
    delete[] table_;
    table_ = new int[newCap];
    for (int i = 0; i < newCap; ++i) table_[i] = -1;
    tableCap_ = newCap;
    for (int i = 0; i < n_; ++i) tablePut(i);
}

void Graph::growVertices() {
    int first = (hint_ > kInitialVertexCap) ? hint_ : kInitialVertexCap;
    int newCap = (cap_ == 0) ? first : cap_ * 2;
    Vertex* nv = new Vertex[newCap]();
    for (int i = 0; i < n_; ++i) nv[i] = v_[i];
    delete[] v_;
    v_ = nv;
    cap_ = newCap;
}

bool Graph::addVertex(int id) {
    if (find(id) != -1) return false;
    if (n_ == cap_) growVertices();
    if ((n_ + 1) * 2 > tableCap_) growTable();
    Vertex& v = v_[n_];
    v.id = id;
    v.outHead = v.outTail = v.inHead = v.inTail = nullptr;
    v.outDeg = v.inDeg = 0;
    tablePut(n_);
    ++n_;
    return true;
}

bool Graph::addEdge(int prereqId, int courseId) {
    return tryAddEdge(prereqId, courseId) == EDGE_OK;
}

EdgeResult Graph::tryAddEdge(int prereqId, int courseId) {
    int p = find(prereqId);
    if (p < 0) return EDGE_UNKNOWN_PREREQ;
    int c = find(courseId);
    if (c < 0) return EDGE_UNKNOWN_COURSE;
    if (p == c) return EDGE_SELF_LOOP;
    for (const EdgeNode* e = v_[p].outHead; e; e = e->next) {
        if (e->to == c) return EDGE_DUPLICATE;
    }
    appendEdge(v_[p].outHead, v_[p].outTail, c);
    appendEdge(v_[c].inHead, v_[c].inTail, p);
    ++v_[p].outDeg;
    ++v_[c].inDeg;
    ++m_;
    return EDGE_OK;
}

bool Graph::hasVertex(int id) const { return find(id) >= 0; }

bool Graph::hasEdge(int prereqId, int courseId) const {
    int p = find(prereqId);
    int c = find(courseId);
    if (p < 0 || c < 0) return false;
    for (const EdgeNode* e = v_[p].outHead; e; e = e->next) {
        if (e->to == c) return true;
    }
    return false;
}

int Graph::idAt(int index) const {
    if (index < 0 || index >= n_) return -1;
    return v_[index].id;
}

int Graph::directDependents(int id) const {
    int i = find(id);
    return i < 0 ? -1 : v_[i].outDeg;
}

int Graph::directPrereqs(int id) const {
    int i = find(id);
    return i < 0 ? -1 : v_[i].inDeg;
}

// One engine for all four traversals. Vertices are marked when they are first
// reached, so each is visited at most once and cycles cannot loop forever.
// Results are recorded at the moment of discovery, which for both BFS and a
// preorder DFS is exactly the visiting order.
bool Graph::traverse(int startId, bool forward, bool depthFirst, IdList& out) const {
    int s = find(startId);
    if (s < 0) {
        out.count = 0;
        return false;
    }
    out.reserve(n_);
    unsigned char* seen = new unsigned char[n_]();
    seen[s] = 1;

    if (depthFirst) {
        // Explicit stack (no recursion, so a very long chain cannot overflow
        // the call stack). Frame k holds the next edge still to try out of the
        // k-th vertex on the current path; each vertex is pushed at most once.
        EdgeNode** stackE = new EdgeNode*[n_];
        stackE[0] = forward ? v_[s].outHead : v_[s].inHead;
        int top = 1;
        while (top > 0) {
            EdgeNode* e = stackE[top - 1];
            if (!e) {
                --top;
                continue;
            }
            stackE[top - 1] = e->next;
            int w = e->to;
            if (!seen[w]) {
                seen[w] = 1;
                out.ids[out.count] = v_[w].id;
                out.depth[out.count] = top;  // the start sits at stack index 0
                ++out.count;
                stackE[top] = forward ? v_[w].outHead : v_[w].inHead;
                ++top;
            }
        }
        delete[] stackE;
    } else {
        int* queue = new int[n_];
        int* dist = new int[n_];
        int qh = 0;
        int qt = 0;
        queue[qt++] = s;
        dist[s] = 0;
        while (qh < qt) {
            int u = queue[qh++];
            for (const EdgeNode* e = forward ? v_[u].outHead : v_[u].inHead; e; e = e->next) {
                int w = e->to;
                if (!seen[w]) {
                    seen[w] = 1;
                    dist[w] = dist[u] + 1;
                    queue[qt++] = w;
                    out.ids[out.count] = v_[w].id;
                    out.depth[out.count] = dist[w];
                    ++out.count;
                }
            }
        }
        delete[] dist;
        delete[] queue;
    }
    delete[] seen;
    return true;
}

bool Graph::bfsUnlocks(int startId, IdList& out) const { return traverse(startId, true, false, out); }
bool Graph::dfsUnlocks(int startId, IdList& out) const { return traverse(startId, true, true, out); }
bool Graph::bfsPrereqs(int startId, IdList& out) const { return traverse(startId, false, false, out); }
bool Graph::dfsPrereqs(int startId, IdList& out) const { return traverse(startId, false, true, out); }

int Graph::countUnlocked(int id) const {
    IdList tmp;
    if (!traverse(id, true, false, tmp)) return -1;
    return tmp.count;
}

// Kahn's algorithm. order[] receives vertex indices in a valid order and
// level[] the longest prerequisite chain ending at each one. If the graph has a
// cycle, the vertices on or behind it never reach indegree 0, so fewer than
// n_ vertices are placed.
int Graph::kahn(int* order, int* level) const {
    int* indeg = new int[n_];
    int qh = 0;
    int qt = 0;
    for (int i = 0; i < n_; ++i) {
        indeg[i] = v_[i].inDeg;
        level[i] = 0;
        if (indeg[i] == 0) order[qt++] = i;
    }
    while (qh < qt) {
        int u = order[qh++];
        for (const EdgeNode* e = v_[u].outHead; e; e = e->next) {
            int w = e->to;
            if (level[u] + 1 > level[w]) level[w] = level[u] + 1;
            if (--indeg[w] == 0) order[qt++] = w;
        }
    }
    delete[] indeg;
    return qt;
}

bool Graph::hasCycle() const {
    if (n_ == 0) return false;
    int* order = new int[n_];
    int* level = new int[n_];
    int placed = kahn(order, level);
    delete[] level;
    delete[] order;
    return placed != n_;
}

bool Graph::topoOrder(IdList& out) const {
    out.count = 0;
    if (n_ == 0) return true;
    int* order = new int[n_];
    int* level = new int[n_];
    int placed = kahn(order, level);
    bool ok = (placed == n_);
    if (ok) {
        out.reserve(n_);
        for (int i = 0; i < n_; ++i) {
            out.ids[i] = v_[order[i]].id;
            out.depth[i] = level[order[i]];
        }
        out.count = n_;
    }
    delete[] level;
    delete[] order;
    return ok;
}
