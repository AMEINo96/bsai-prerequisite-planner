#include "hash_table.h"

HashTable::HashTable(int capacity)
    : buckets_(nullptr), capacity_(capacity > 0 ? capacity : 101), count_(0) {
    buckets_ = new HashNode*[capacity_];
    for (int i = 0; i < capacity_; ++i) {
        buckets_[i] = nullptr;
    }
}

HashTable::~HashTable() {
    clear();
    delete[] buckets_;
    buckets_ = nullptr;
}

int HashTable::hash(int id) const {
    int h = id % capacity_;
    return (h < 0) ? (h + capacity_) : h;
}

bool HashTable::insert(int id, ListNode* node) {
    // TODO (Role 2): Check for duplicate ID, insert HashNode at bucket head
    (void)id;
    (void)node;
    return false;
}

ListNode* HashTable::findById(int id) const {
    // TODO (Role 2): Hash id and traverse bucket chain
    (void)id;
    return nullptr;
}

int HashTable::size() const {
    return count_;
}

int HashTable::capacity() const {
    return capacity_;
}

void HashTable::clear() {
    for (int i = 0; i < capacity_; ++i) {
        HashNode* curr = buckets_[i];
        while (curr != nullptr) {
            HashNode* next = curr->next;
            delete curr;
            curr = next;
        }
        buckets_[i] = nullptr;
    }
    count_ = 0;
}
