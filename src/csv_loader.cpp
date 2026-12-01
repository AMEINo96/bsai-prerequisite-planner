#include "csv_loader.h"
#include "hash_table.h"
#include "graph.h"

#include <cerrno>
#include <climits>
#include <cstdlib>
#include <fstream>
#include <iostream>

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

// ---------- Edges loader (Role 2) ----------
int loadEdgesCSV(const std::string& filepath, const HashTable& index, Graph& graph) {
    // TODO (Role 2): Open filepath, parse prereq_id,course_id,
    // validate both IDs exist in HashTable, add edge to Graph.
    (void)filepath;
    (void)index;
    (void)graph;
    return 0;
}