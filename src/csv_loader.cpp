#include "csv_loader.h"
#include "hash_table.h"
#include "graph.h"

#include <cerrno>
#include <climits>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <new>

// ---------- Helpers for the records loader (Role 1) ----------
namespace {

const int RECORD_FIELDS = 5;

// Removes spaces, tabs and '\r' (Windows line endings) from both ends.
std::string trim(const std::string& text) {
    const char* blanks = " \t\r\n";
    std::string::size_type first = text.find_first_not_of(blanks);
    if (first == std::string::npos) {
        return "";
    }
    std::string::size_type last = text.find_last_not_of(blanks);
    return text.substr(first, last - first + 1);
}

// Splits a line at commas. Succeeds only if there are exactly 5 fields.
bool splitRecordLine(const std::string& line, std::string (&fields)[RECORD_FIELDS]) {
    std::string::size_type start = 0;
    for (int i = 0; i < RECORD_FIELDS; ++i) {
        std::string::size_type comma = line.find(',', start);
        bool isLast = (i == RECORD_FIELDS - 1);

        // The last field must have no comma after it; all others must have one.
        if (isLast != (comma == std::string::npos)) {
            return false;
        }
        std::string::size_type length = isLast ? std::string::npos : comma - start;
        fields[i] = trim(line.substr(start, length));
        start = comma + 1;
    }
    return true;
}

// Converts the whole string to an int. Rejects "", "abc", "4x" and overflow.
bool parseInt(const std::string& text, int& out) {
    if (text.empty()) {
        return false;
    }
    char* end = nullptr;
    errno = 0;
    long value = std::strtol(text.c_str(), &end, 10);
    if (*end != '\0' || errno == ERANGE || value < INT_MIN || value > INT_MAX) {
        return false;
    }
    out = static_cast<int>(value);
    return true;
}

} // namespace

// ---------- Records loader (Role 1) ----------
int loadRecordsCSV(const std::string& filepath, LinkedList& list, HashTable* index) {
    std::ifstream file(filepath.c_str());
    if (!file.is_open()) {
        std::cerr << "Error: cannot open records file: " << filepath << "\n";
        return -1;
    }

    std::string line;
    int lineNumber = 0;
    int loaded = 0;

    while (std::getline(file, line)) {
        ++lineNumber;

        // Some editors put an invisible UTF-8 marker at the start of a file.
        if (lineNumber == 1 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) {
            line.erase(0, 3);
        }

        line = trim(line);
        if (line.empty()) {
            continue;
        }

        std::string fields[RECORD_FIELDS];
        if (!splitRecordLine(line, fields)) {
            std::cerr << "Rejected line " << lineNumber << ": expected 5 fields\n";
            continue;
        }
        if (lineNumber == 1 && fields[0] == "id") {
            continue; // header row
        }

        int id = 0;
        int creditHours = 0;
        int semester = 0;
        if (!parseInt(fields[0], id) || !parseInt(fields[3], creditHours) ||
            !parseInt(fields[4], semester)) {
            std::cerr << "Rejected line " << lineNumber << ": invalid number\n";
            continue;
        }
        if (id <= 0 || creditHours < 0 || semester <= 0 ||
            fields[1].empty() || fields[2].empty()) {
            std::cerr << "Rejected line " << lineNumber << ": empty or out-of-range value\n";
            continue;
        }
        if (list.findById(id) != nullptr) {
            std::cerr << "Rejected line " << lineNumber << ": duplicate course ID " << id << "\n";
            continue;
        }

        ListNode* node = list.insert(Record(id, fields[1], fields[2], creditHours, semester));
        if (node == nullptr) {
            std::cerr << "Error: out of memory at line " << lineNumber << "\n";
            break;
        }
        if (index != nullptr) {
            index->insert(id, node); // index the same node, not a copy
        }
        ++loaded;
    }

    return loaded;
}

// ---------- Helpers for the edges loader (Role 2) ----------
namespace {

// Splits "prereq_id,course_id" at its single comma. Fails unless there are
// exactly 2 fields (so "1", "1,2,3" and "" are all rejected).
bool splitEdgeLine(const std::string& line, std::string& first, std::string& second) {
    std::string::size_type comma = line.find(',');
    if (comma == std::string::npos || line.find(',', comma + 1) != std::string::npos) {
        return false;
    }
    first = trim(line.substr(0, comma));
    second = trim(line.substr(comma + 1));
    return true;
}

// Remembers which (prereq, course) pairs were already accepted so a repeated
// row can be rejected. Plain growing arrays: no STL containers allowed.
class SeenEdges {
public:
    SeenEdges() : prereqs_(nullptr), courses_(nullptr), count_(0), capacity_(0) {}
    ~SeenEdges() {
        delete[] prereqs_;
        delete[] courses_;
    }
    SeenEdges(const SeenEdges&) = delete;
    SeenEdges& operator=(const SeenEdges&) = delete;

    bool contains(int prereq, int course) const {
        for (int i = 0; i < count_; ++i) {
            if (prereqs_[i] == prereq && courses_[i] == course) {
                return true;
            }
        }
        return false;
    }

    // Returns false only if memory could not be allocated.
    bool add(int prereq, int course) {
        if (count_ == capacity_ && !grow()) {
            return false;
        }
        prereqs_[count_] = prereq;
        courses_[count_] = course;
        ++count_;
        return true;
    }

private:
    bool grow() {
        int newCapacity = (capacity_ == 0) ? 64 : capacity_ * 2;
        int* newPrereqs = new (std::nothrow) int[newCapacity];
        int* newCourses = new (std::nothrow) int[newCapacity];
        if (newPrereqs == nullptr || newCourses == nullptr) {
            delete[] newPrereqs;
            delete[] newCourses;
            return false;
        }
        for (int i = 0; i < count_; ++i) {
            newPrereqs[i] = prereqs_[i];
            newCourses[i] = courses_[i];
        }
        delete[] prereqs_;
        delete[] courses_;
        prereqs_ = newPrereqs;
        courses_ = newCourses;
        capacity_ = newCapacity;
        return true;
    }

    int* prereqs_;
    int* courses_;
    int count_;
    int capacity_;
};

} // namespace

// ---------- Edges loader (Role 2) ----------
int loadEdgesCSV(const std::string& filepath, const HashTable& index, Graph& graph) {
    std::ifstream file(filepath.c_str());
    if (!file.is_open()) {
        std::cerr << "Error: cannot open edges file: " << filepath << "\n";
        return -1;
    }

    SeenEdges seen;
    std::string line;
    int lineNumber = 0;
    int loaded = 0;
    int rejected = 0;

    while (std::getline(file, line)) {
        ++lineNumber;

        // Skip the invisible UTF-8 marker some editors add to the first line.
        if (lineNumber == 1 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) {
            line.erase(0, 3);
        }

        line = trim(line);
        if (line.empty()) {
            continue;
        }

        std::string firstText;
        std::string secondText;
        if (!splitEdgeLine(line, firstText, secondText)) {
            std::cerr << "Rejected edge line " << lineNumber << ": expected 2 fields\n";
            ++rejected;
            continue;
        }
        if (lineNumber == 1 && firstText == "prereq_id") {
            continue; // header row
        }

        int prereqId = 0;
        int courseId = 0;
        if (!parseInt(firstText, prereqId) || !parseInt(secondText, courseId)) {
            std::cerr << "Rejected edge line " << lineNumber << ": invalid number\n";
            ++rejected;
            continue;
        }

        // Both endpoints must be real courses that were loaded from records.csv.
        if (index.findById(prereqId) == nullptr) {
            std::cerr << "Rejected edge line " << lineNumber << ": unknown prerequisite ID "
                      << prereqId << "\n";
            ++rejected;
            continue;
        }
        if (index.findById(courseId) == nullptr) {
            std::cerr << "Rejected edge line " << lineNumber << ": unknown course ID "
                      << courseId << "\n";
            ++rejected;
            continue;
        }
        if (prereqId == courseId) {
            std::cerr << "Rejected edge line " << lineNumber << ": course " << courseId
                      << " cannot be its own prerequisite\n";
            ++rejected;
            continue;
        }
        if (seen.contains(prereqId, courseId)) {
            std::cerr << "Rejected edge line " << lineNumber << ": duplicate edge "
                      << prereqId << " -> " << courseId << "\n";
            ++rejected;
            continue;
        }

        // Valid edge. Make sure both vertices exist, then add the edge. The
        // addVertex result is ignored on purpose: it may report "already there".
        graph.addVertex(prereqId);
        graph.addVertex(courseId);
        if (!graph.addEdge(prereqId, courseId)) {
            std::cerr << "Rejected edge line " << lineNumber << ": graph refused edge "
                      << prereqId << " -> " << courseId << "\n";
            ++rejected;
            continue;
        }
        if (!seen.add(prereqId, courseId)) {
            std::cerr << "Error: out of memory at edge line " << lineNumber << "\n";
            ++loaded; // this edge is already in the graph
            break;
        }
        ++loaded;
    }

    if (rejected > 0) {
        std::cerr << "Edges: " << loaded << " loaded, " << rejected << " rejected\n";
    }
    return loaded;
}

// ---------- Vertex registration (Role 2) ----------
void addAllVertices(const LinkedList& list, Graph& graph) {
    for (ListNode* curr = list.getHead(); curr != nullptr; curr = curr->next) {
        graph.addVertex(curr->data.id); // result ignored: "already present" is fine
    }
}
