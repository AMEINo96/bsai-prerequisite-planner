#ifndef RECORD_H
#define RECORD_H

#include <string>

/**
 * @brief Represents a single course in the BSAI degree plan.
 *
 * Owned by Role 1 (Storage). Shared across all four components.
 */
struct Record {
    int id;
    std::string code;
    std::string title;
    int credit_hours;
    int semester;
    int unlocked_count; // Computed by Component 3/4 for prerequisite ranking

    Record()
        : id(0), code(""), title(""), credit_hours(0), semester(0), unlocked_count(0) {}

    Record(int id, const std::string& code, const std::string& title,
           int credit_hours, int semester)
        : id(id), code(code), title(title),
          credit_hours(credit_hours), semester(semester), unlocked_count(0) {}
};

#endif // RECORD_H
