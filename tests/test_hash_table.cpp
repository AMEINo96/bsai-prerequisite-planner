#include <cassert>
#include <iostream>
#include "hash_table.h"
#include "csv_loader.h"

// Role 2 (Validation & Lookup): Add at least 3 unit tests for HashTable & edges validation.
int main() {
    HashTable table(11);
    assert(table.size() == 0);
    assert(table.capacity() == 11);

    // TODO (Role 2): Test insert, findById, duplicate rejection, and collision chaining
    std::cout << "[test_hash_table] Skeleton checks passed.\n";
    return 0;
}
