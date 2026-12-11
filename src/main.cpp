#include <cctype>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "linked_list.h"
#include "hash_table.h"
#include "graph.h"
#include "merge_sort.h"
#include "csv_loader.h"

namespace {
// Consume an entire line so malformed input cannot leave cin stuck.
bool readInt(const char* prompt, int& value) {
    std::string line;
    while (true) {
        std::cout << prompt;
        if (!std::getline(std::cin, line)) return false;
        std::istringstream input(line);
        char extra;
        if ((input >> value) && !(input >> extra)) return true;
        std::cout << "Enter a whole number.\n";
    }
}

std::string trimCopy(const std::string& text) {
    std::size_t start = 0;
    while (start < text.size() && std::isspace(static_cast<unsigned char>(text[start]))) {
        ++start;
    }
    std::size_t end = text.size();
    while (end > start && std::isspace(static_cast<unsigned char>(text[end - 1]))) {
        --end;
    }
    return text.substr(start, end - start);
}

std::string toUpperASCII(const std::string& text) {
    std::string out = text;
    for (std::size_t i = 0; i < out.size(); ++i) {
        out[i] = static_cast<char>(std::toupper(static_cast<unsigned char>(out[i])));
    }
    return out;
}

ListNode* resolveCourse(const std::string& rawInput, const LinkedList& courses, const HashTable& index) {
    std::string token = trimCopy(rawInput);
    if (token.empty()) return nullptr;

    std::istringstream numInput(token);
    int id = 0;
    char extra = '\0';
    if ((numInput >> id) && !(numInput >> extra)) {
        return index.findById(id);
    }

    std::string targetCode = toUpperASCII(token);
    for (ListNode* node = courses.getHead(); node != nullptr; node = node->next) {
        if (toUpperASCII(node->data.code) == targetCode) {
            return node;
        }
    }
    return nullptr;
}

bool readCourse(const char* prompt, const LinkedList& courses, const HashTable& index, ListNode*& outNode) {
    std::string line;
    std::cout << prompt;
    if (!std::getline(std::cin, line)) return false;
    outNode = resolveCourse(line, courses, index);
    return true;
}

int sumCredits(const IdList& result, const HashTable& index) {
    int totalCredits = 0;
    for (int i = 0; i < result.count; ++i) {
        ListNode* node = index.findById(result.ids[i]);
        if (node != nullptr) {
            totalCredits += node->data.credit_hours;
        }
    }
    return totalCredits;
}

bool containsId(const std::vector<int>& ids, int targetId) {
    for (std::size_t i = 0; i < ids.size(); ++i) {
        if (ids[i] == targetId) return true;
    }
    return false;
}

void printCourse(const Record& course) {
    std::cout << course.id << " | " << course.code << " | " << course.title
              << " | " << course.credit_hours << " credits | semester "
              << course.semester << '\n';
}

void printTraversal(const IdList& result, const HashTable& index) {
    if (result.count == 0) std::cout << "No related courses.\n";
    for (int i = 0; i < result.count; ++i) {
        ListNode* node = index.findById(result.ids[i]);
        if (node != nullptr) {
            std::cout << "  " << result.depth[i] << " hop(s): ";
            printCourse(node->data);
        }
    }
    std::cout << "Total: " << result.count << '\n';
}
} // namespace

int main(int argc, char* argv[]) {
    if (argc == 2 && std::string(argv[1]) == "--help") {
        std::cout << "Usage: bsai_planner [records.csv edges.csv]\n"
                     "Default paths: data/records.csv and data/edges.csv (from repository root).\n";
        return 0;
    }
    if (argc != 1 && argc != 3) {
        std::cerr << "Usage: bsai_planner [records.csv edges.csv]\n";
        return 1;
    }
    const std::string recordsPath = argc == 3 ? argv[1] : "data/records.csv";
    const std::string edgesPath = argc == 3 ? argv[2] : "data/edges.csv";
    // Reverse destruction order keeps records alive until after the index.
    LinkedList courses;
    HashTable index;
    Graph graph;
    int records = loadRecordsCSV(recordsPath, courses, &index);
    if (records < 0) return 1;
    if (index.size() != courses.size()) {
        std::cerr << "Error: not all courses could be indexed.\n";
        return 1;
    }
    addAllVertices(courses, graph); // Isolated courses must exist too.
    int edges = loadEdgesCSV(edgesPath, index, graph);
    if (edges < 0) return 1;
    std::cout << "BSAI Prerequisite Planner\nLoaded " << records
              << " courses and " << edges << " prerequisite links.\n";
    if (graph.hasCycle())
        std::cout << "Warning: prerequisite cycle detected. Traversals remain available; "
                     "a valid prerequisite order is unavailable.\n";
    std::cout << "Unlock results mean downstream dependents, not immediate enrollment eligibility.\n";

    int choice;
    while (readInt("\n1. List courses\n2. Find course by ID\n3. What does a course unlock? (BFS)\n"
                   "4. Show prerequisites (BFS)\n5. Rank by total dependents\n"
                   "6. Show prerequisite order\n7. Check enrollment eligibility\n0. Exit\nChoice: ", choice)) {
        if (choice == 0) break;
        if (choice == 1) {
            for (ListNode* node = courses.getHead(); node != nullptr; node = node->next)
                printCourse(node->data);
            if (courses.isEmpty()) std::cout << "No courses loaded.\n";
        } else if (choice >= 2 && choice <= 4) {
            ListNode* node = nullptr;
            if (!readCourse("Course ID (or code): ", courses, index, node)) break;
            if (node == nullptr) {
                std::cout << "Course ID not found.\n";
                continue;
            }
            printCourse(node->data);
            if (choice != 2) {
                IdList result;
                if (choice == 3) {
                    graph.bfsUnlocks(node->data.id, result);
                    printTraversal(result, index);
                } else {
                    graph.bfsPrereqs(node->data.id, result);
                    printTraversal(result, index);
                    std::cout << "Total: " << result.count << " prerequisites ("
                              << sumCredits(result, index) << " credits)\n";
                }
            }
        } else if (choice == 5) {
            int top;
            if (!readInt("Number of courses (0 = all): ", top)) break;
            if (top < 0) {
                std::cout << "Enter zero or a positive number.\n";
                continue;
            }
            int count = 0;
            ListNode** ranked = rankCourses(courses, graph, count);
            printRanking(ranked, count, top);
            delete[] ranked; // Course nodes remain owned by the list.
        } else if (choice == 6) {
            IdList order;
            if (!graph.topoOrder(order)) {
                std::cout << "Cannot order courses: prerequisite cycle detected.\n";
            } else {
                std::cout << "Prerequisite order (levels are dependency depth, not semesters):\n";
                for (int i = 0; i < order.count; ++i) {
                    std::cout << "Level " << order.depth[i] << ": ";
                    ListNode* node = index.findById(order.ids[i]);
                    if (node != nullptr) printCourse(node->data);
                }
                if (order.count == 0) std::cout << "No courses loaded.\n";
            }
        } else if (choice == 7) {
            ListNode* target = nullptr;
            if (!readCourse("Target course ID (or code): ", courses, index, target)) break;
            if (target == nullptr) {
                std::cout << "Course ID not found.\n";
                continue;
            }
            printCourse(target->data);

            std::cout << "Completed course IDs/codes (comma-separated, or 'none'): ";
            std::string completedLine;
            if (!std::getline(std::cin, completedLine)) break;

            std::vector<int> completedIds;
            std::string trimmedCompleted = trimCopy(completedLine);
            if (!trimmedCompleted.empty() && toUpperASCII(trimmedCompleted) != "NONE") {
                std::istringstream ss(trimmedCompleted);
                std::string token;
                while (std::getline(ss, token, ',')) {
                    std::string cleanToken = trimCopy(token);
                    if (cleanToken.empty()) continue;
                    ListNode* completedNode = resolveCourse(cleanToken, courses, index);
                    if (completedNode == nullptr) {
                        std::cout << "Warning: unknown completed course '" << cleanToken << "' ignored.\n";
                    } else if (!containsId(completedIds, completedNode->data.id)) {
                        completedIds.push_back(completedNode->data.id);
                    }
                }
            }

            IdList prereqs;
            graph.bfsPrereqs(target->data.id, prereqs);
            std::vector<ListNode*> missingDirect;
            for (int i = 0; i < prereqs.count; ++i) {
                if (prereqs.depth[i] == 1 && !containsId(completedIds, prereqs.ids[i])) {
                    ListNode* pNode = index.findById(prereqs.ids[i]);
                    if (pNode != nullptr) missingDirect.push_back(pNode);
                }
            }

            if (missingDirect.empty()) {
                std::cout << "Eligible to enroll!\n";
            } else {
                std::cout << "Not eligible yet. Missing direct prerequisite(s):\n";
                for (std::size_t i = 0; i < missingDirect.size(); ++i) {
                    std::cout << "  - ";
                    printCourse(missingDirect[i]->data);
                }
            }
        } else {
            std::cout << "Choose an option from 0 to 6. Use 7 to check enrollment eligibility.\n";
        }
    }
    std::cout << "Goodbye.\n";
    return 0;
}
