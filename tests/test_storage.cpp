#include <cassert>
#include <iostream>
#include "linked_list.h"
#include "csv_loader.h"

// Role 1 (Storage): Add at least 3 unit tests for LinkedList & records loader.
int main() {
    LinkedList list;
    assert(list.isEmpty());
    assert(list.size() == 0);

    // TODO (Role 1): Test insert, findById, and CSV loading
    std::cout << "[test_storage] Skeleton checks passed.\n";
    return 0;
}
