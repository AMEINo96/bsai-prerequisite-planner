#include <cassert>
#include <iostream>
#include "linked_list.h"
#include "merge_sort.h"

// Role 3 (Smart Feature): unit tests for the merge sort ranking.
// These tests set unlocked_count by hand so they do not depend on Graph.

static ListNode* addCourse(LinkedList& list, int id, int unlocked) {
    Record r(id, "C" + std::to_string(id), "Course", 3, 1);
    r.unlocked_count = unlocked;
    return list.insert(r);
}

// Test 1: empty and single-element inputs do not crash or change anything.
static void testEmptyAndSingle() {
    mergeSortByImportance(nullptr, 0, -1);

    LinkedList empty;
    int n = -1;
    ListNode** none = buildRankingArray(empty, n);
    assert(none == nullptr);
    assert(n == 0);

    LinkedList one;
    addCourse(one, 7, 3);
    ListNode** arr = buildRankingArray(one, n);
    assert(n == 1);
    mergeSortByImportance(arr, 0, n - 1);
    assert(arr[0]->data.id == 7);
    delete[] arr;
}

// Test 2: sorted by unlocked_count, highest first.
static void testDescendingOrder() {
    LinkedList list;
    addCourse(list, 1, 2);
    addCourse(list, 2, 9);
    addCourse(list, 3, 0);
    addCourse(list, 4, 5);
    addCourse(list, 5, 7);

    int n = 0;
    ListNode** arr = buildRankingArray(list, n);
    assert(n == 5);
    mergeSortByImportance(arr, 0, n - 1);

    int expected_ids[5] = {2, 5, 4, 1, 3};
    for (int i = 0; i < 5; ++i) {
        assert(arr[i]->data.id == expected_ids[i]);
    }
    delete[] arr;
}

// Test 3: equal counts are ordered by ascending course ID.
static void testTieBreakById() {
    LinkedList list;
    addCourse(list, 30, 4);
    addCourse(list, 10, 4);
    addCourse(list, 20, 4);
    addCourse(list, 5, 6);

    int n = 0;
    ListNode** arr = buildRankingArray(list, n);
    mergeSortByImportance(arr, 0, n - 1);

    int expected_ids[4] = {5, 10, 20, 30};
    for (int i = 0; i < 4; ++i) {
        assert(arr[i]->data.id == expected_ids[i]);
    }
    delete[] arr;
}

// Test 4: already sorted and reverse-sorted inputs both work.
static void testSortedAndReversedInput() {
    LinkedList asc;
    LinkedList desc;
    for (int i = 1; i <= 8; ++i) {
        addCourse(asc, i, i);          // ascending counts (worst order for us)
        addCourse(desc, i, 9 - i);     // already descending counts
    }
    int n = 0;
    ListNode** a = buildRankingArray(asc, n);
    mergeSortByImportance(a, 0, n - 1);
    for (int i = 0; i < n; ++i) {
        assert(a[i]->data.id == 8 - i);
    }
    delete[] a;

    ListNode** d = buildRankingArray(desc, n);
    mergeSortByImportance(d, 0, n - 1);
    for (int i = 0; i < n; ++i) {
        assert(d[i]->data.id == i + 1);
    }
    delete[] d;
}

// Test 5: the ranking shares the list's nodes (pointers, not copies) and
// leaves the original list order untouched.
static void testSharesStoreWithList() {
    LinkedList list;
    ListNode* a = addCourse(list, 1, 1);
    ListNode* b = addCourse(list, 2, 5);
    ListNode* c = addCourse(list, 3, 3);

    int n = 0;
    ListNode** arr = buildRankingArray(list, n);
    mergeSortByImportance(arr, 0, n - 1);

    assert(arr[0] == b);
    assert(arr[1] == c);
    assert(arr[2] == a);

    // Original list order is unchanged: 1 -> 2 -> 3
    assert(list.getHead() == a);
    assert(a->next == b);
    assert(b->next == c);
    assert(c->next == nullptr);
    delete[] arr;
}

// Test 6: sorting only a sub-range leaves the rest untouched.
static void testPartialRange() {
    LinkedList list;
    addCourse(list, 1, 1);
    addCourse(list, 2, 2);
    addCourse(list, 3, 3);
    addCourse(list, 4, 4);

    int n = 0;
    ListNode** arr = buildRankingArray(list, n);
    mergeSortByImportance(arr, 1, 3);
    assert(arr[0]->data.id == 1);
    assert(arr[1]->data.id == 4);
    assert(arr[2]->data.id == 3);
    assert(arr[3]->data.id == 2);
    delete[] arr;
}

int main() {
    testEmptyAndSingle();
    testDescendingOrder();
    testTieBreakById();
    testSortedAndReversedInput();
    testSharesStoreWithList();
    testPartialRange();
    std::cout << "[test_merge_sort] All 6 tests passed.\n";
    return 0;
}