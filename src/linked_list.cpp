#include "linked_list.h"

LinkedList::LinkedList() : head_(nullptr), tail_(nullptr), count_(0) {}

LinkedList::~LinkedList() {
    clear();
}

ListNode* LinkedList::insert(const Record& rec) {
    // TODO (Role 1): Allocate ListNode, append to list, update head_/tail_/count_
    (void)rec;
    return nullptr;
}

ListNode* LinkedList::findById(int id) const {
    // TODO (Role 1): Traverse list and return node matching id
    (void)id;
    return nullptr;
}

int LinkedList::size() const {
    return count_;
}

bool LinkedList::isEmpty() const {
    return count_ == 0;
}

ListNode* LinkedList::getHead() const {
    return head_;
}

void LinkedList::clear() {
    ListNode* curr = head_;
    while (curr != nullptr) {
        ListNode* next = curr->next;
        delete curr;
        curr = next;
    }
    head_ = nullptr;
    tail_ = nullptr;
    count_ = 0;
}
