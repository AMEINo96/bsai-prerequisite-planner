#include <iostream>
#include <sstream>
#include <string>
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
                   "6. Show prerequisite order\n0. Exit\nChoice: ", choice)) {
        if (choice == 0) break;
        if (choice == 1) {
            for (ListNode* node = courses.getHead(); node != nullptr; node = node->next)
                printCourse(node->data);
            if (courses.isEmpty()) std::cout << "No courses loaded.\n";
        } else if (choice >= 2 && choice <= 4) {
            int id;
            if (!readInt("Course ID: ", id)) break;
            ListNode* node = index.findById(id);
            if (node == nullptr) {
                std::cout << "Course ID not found.\n";
                continue;
            }
            printCourse(node->data);
            if (choice != 2) {
                IdList result;
                if (choice == 3) graph.bfsUnlocks(id, result);
                else graph.bfsPrereqs(id, result);
                printTraversal(result, index);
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
        } else {
            std::cout << "Choose an option from 0 to 6.\n";
        }
    }
    std::cout << "Goodbye.\n";
    return 0;
}
