#include "hash_table.h"
#include <new>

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
    if (node == nullptr) {
        return false; // nothing to index
    }

    int slot = hash(id);

    // Reject duplicates: walk the chain of this bucket looking for the same key.
    for (HashNode* curr = buckets_[slot]; curr != nullptr; curr = curr->next) {
        if (curr->key == id) {
            return false;
        }
    }

    // Insert at the head of the chain (O(1)). The HashNode only stores the
    // pointer; the LinkedList keeps ownership of the ListNode.
    HashNode* entry = new (std::nothrow) HashNode(id, node);
    if (entry == nullptr) {
        return false; // out of memory
    }
    entry->next = buckets_[slot];
    buckets_[slot] = entry;
    ++count_;
    return true;
}

ListNode* HashTable::findById(int id) const {
    for (HashNode* curr = buckets_[hash(id)]; curr != nullptr; curr = curr->next) {
        if (curr->key == id) {
            return curr->record_node;
        }
    }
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
