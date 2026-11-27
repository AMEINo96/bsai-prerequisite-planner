#ifndef LINKED_LIST_H
#define LINKED_LIST_H

#include "record.h"

/**
 * @brief Node in the Component 1 linked list.
 *
 * Component 2 (HashTable) indexes pointers to these exact ListNode objects
 * rather than copying Record data.
 */
struct ListNode {
    Record data;
    ListNode* next;

    explicit ListNode(const Record& rec) : data(rec), next(nullptr) {}
};

/**
 * @brief Component 1: Linked list storing all loaded course records.
 *
 * Owned by Role 1 (Storage). No STL containers allowed.
 */
class LinkedList {
public:
    LinkedList();
    ~LinkedList();

    // Disable copy to prevent accidental shallow-pointer issues
    LinkedList(const LinkedList&) = delete;
    LinkedList& operator=(const LinkedList&) = delete;

    /**
     * @brief Appends a new course record to the list.
     * @return Pointer to the newly allocated ListNode, or nullptr on failure.
     */
    ListNode* insert(const Record& rec);

    /**
     * @brief Linear scan by course ID.
     * @return Pointer to matching ListNode, or nullptr if not found.
     */
    ListNode* findById(int id) const;

    int size() const;
    bool isEmpty() const;
    ListNode* getHead() const;
    void clear();

private:
    ListNode* head_;
    ListNode* tail_;
    int count_;
};

#endif // LINKED_LIST_H
