#ifndef MERGE_SORT_H
#define MERGE_SORT_H

#include "linked_list.h"

/**
 * @brief Component 4: Merge sort ranking over the shared course store.
 *
 * Owned by Role 3 (Smart feature). No STL containers allowed.
 *
 * Sorts an array of ListNode* pointers in descending order of
 * data.unlocked_count (ties broken by ascending course ID).
 */
void mergeSortByImportance(ListNode** arr, int left, int right);

#endif // MERGE_SORT_H
