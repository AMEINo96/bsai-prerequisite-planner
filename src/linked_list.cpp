#include "linked_list.h"
#include <new>

LinkedList::LinkedList() : head_(nullptr), tail_(nullptr), count_(0) {}

LinkedList::~LinkedList() {
    clear();
}

ListNode* LinkedList::insert(const Record& rec) {
    ListNode* node = new (std::nothrow) ListNode(rec);
    if (node == nullptr) {
        return nullptr;
    }

    if (head_ == nullptr) {
        head_ = node;          // first node in the list
    } else {
        tail_->next = node;    // link after the current last node
    }
    tail_ = node;
    ++count_;
    return node;
}

ListNode* LinkedList::findById(int id) const {
    for (ListNode* curr = head_; curr != nullptr; curr = curr->next) {
        if (curr->data.id == id) {
            return curr;
        }
    }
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