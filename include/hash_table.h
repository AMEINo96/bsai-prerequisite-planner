#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include "linked_list.h"

/**
 * @brief Chaining bucket entry storing a pointer to a ListNode.
 *
 * Does not own the ListNode; LinkedList owns the ListNode lifetime.
 */
struct HashNode {
    int key;
    ListNode* record_node;
    HashNode* next;

    HashNode(int k, ListNode* node) : key(k), record_node(node), next(nullptr) {}
};

/**
 * @brief Component 2: Chaining hash table for O(1) average-case lookup by ID.
 *
 * Owned by Role 2 (Validation and lookup). No STL containers allowed.
 */
class HashTable {
public:
    explicit HashTable(int capacity = 101);
    ~HashTable();

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    /**
     * @brief Indexes an existing ListNode by its course ID.
     * @return true if inserted; false if duplicate ID or null node.
     */
    bool insert(int id, ListNode* node);

    /**
     * @brief Looks up a course by ID.
     * @return Pointer to the indexed ListNode, or nullptr if not found.
     */
    ListNode* findById(int id) const;

    int size() const;
    int capacity() const;
    void clear();

private:
    HashNode** buckets_;
    int capacity_;
    int count_;

    int hash(int id) const;
};

#endif // HASH_TABLE_H
