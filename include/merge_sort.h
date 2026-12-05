#ifndef MERGE_SORT_H
#define MERGE_SORT_H

#include "linked_list.h"

class Graph;

/**
 * @brief Component 4: Merge sort ranking over the shared course store.
 *
 * Owned by Role 3 (Smart feature). No STL containers allowed.
 *
 * The ranking works on pointers to the SAME ListNode objects held by the
 * Component 1 linked list (no Record copies), so it shares one store with
 * the hash table and graph.
 *
 * Order: descending data.unlocked_count; ties broken by ascending data.id.
 */

/**
 * @brief Sorts arr[left..right] (inclusive) with top-down merge sort.
 *
 * Stable, O(n log n) in best, average and worst case, O(n) extra space.
 * Safe for empty ranges (left >= right) and for arr == nullptr.
 */
void mergeSortByImportance(ListNode** arr, int left, int right);

/**
 * @brief Sets every record's unlocked_count using Component 3.
 *
 * Calls graph.countUnlocked(id) for each node in the list.
 */
void computeUnlockedCounts(const LinkedList& list, const Graph& graph);

/**
 * @brief Builds a new array of pointers to the list's nodes (list order).
 *
 * @param list Shared store (nodes are NOT copied).
 * @param out_count Receives the number of pointers in the array.
 * @return new[]-allocated array, or nullptr if the list is empty.
 *         The caller must delete[] it (the nodes remain owned by the list).
 */
ListNode** buildRankingArray(const LinkedList& list, int& out_count);

/**
 * @brief Convenience: computes counts, builds the array and sorts it.
 *
 * @return Sorted array (caller must delete[]), or nullptr if the list is empty.
 */
ListNode** rankCourses(const LinkedList& list, const Graph& graph, int& out_count);

/**
 * @brief Prints the top_n entries of a sorted array as a ranked table.
 *
 * Pass top_n <= 0 or top_n > n to print every entry.
 */
void printRanking(ListNode** sorted, int n, int top_n);

#endif // MERGE_SORT_H