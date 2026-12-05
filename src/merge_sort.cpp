#include "merge_sort.h"
#include "graph.h"
#include <iostream>

namespace {

// True if a must come before b in the ranking:
// higher unlocked_count first, then smaller id first.
bool ranksBefore(const ListNode* a, const ListNode* b) {
    if (a->data.unlocked_count != b->data.unlocked_count) {
        return a->data.unlocked_count > b->data.unlocked_count;
    }
    return a->data.id < b->data.id;
}

// Merges the sorted halves arr[left..mid] and arr[mid+1..right] using tmp.
void mergeHalves(ListNode** arr, ListNode** tmp, int left, int mid, int right) {
    int i = left;
    int j = mid + 1;
    int k = left;

    while (i <= mid && j <= right) {
        if (ranksBefore(arr[j], arr[i])) {
            tmp[k++] = arr[j++];
        } else {
            tmp[k++] = arr[i++]; // equal keys keep original order (stable)
        }
    }
    while (i <= mid) {
        tmp[k++] = arr[i++];
    }
    while (j <= right) {
        tmp[k++] = arr[j++];
    }
    for (int p = left; p <= right; ++p) {
        arr[p] = tmp[p];
    }
}

void mergeSortRec(ListNode** arr, ListNode** tmp, int left, int right) {
    if (left >= right) {
        return;
    }
    int mid = left + (right - left) / 2;
    mergeSortRec(arr, tmp, left, mid);
    mergeSortRec(arr, tmp, mid + 1, right);
    mergeHalves(arr, tmp, left, mid, right);
}

} // namespace

void mergeSortByImportance(ListNode** arr, int left, int right) {
    if (arr == nullptr || left < 0 || left >= right) {
        return;
    }
    // One temp buffer, indexed with the same positions as arr.
    ListNode** tmp = new ListNode*[right + 1];
    mergeSortRec(arr, tmp, left, right);
    delete[] tmp;
}

void computeUnlockedCounts(const LinkedList& list, const Graph& graph) {
    for (ListNode* cur = list.getHead(); cur != nullptr; cur = cur->next) {
        cur->data.unlocked_count = graph.countUnlocked(cur->data.id);
    }
}

ListNode** buildRankingArray(const LinkedList& list, int& out_count) {
    out_count = list.size();
    if (out_count <= 0) {
        out_count = 0;
        return nullptr;
    }
    ListNode** arr = new ListNode*[out_count];
    int i = 0;
    for (ListNode* cur = list.getHead(); cur != nullptr && i < out_count; cur = cur->next) {
        arr[i++] = cur;
    }
    out_count = i;
    return arr;
}

ListNode** rankCourses(const LinkedList& list, const Graph& graph, int& out_count) {
    computeUnlockedCounts(list, graph);
    ListNode** arr = buildRankingArray(list, out_count);
    if (arr != nullptr) {
        mergeSortByImportance(arr, 0, out_count - 1);
    }
    return arr;
}

void printRanking(ListNode** sorted, int n, int top_n) {
    if (sorted == nullptr || n <= 0) {
        std::cout << "No courses to rank.\n";
        return;
    }
    int limit = (top_n <= 0 || top_n > n) ? n : top_n;
    std::cout << "Rank  ID   Code     Dependents  Title\n";
    for (int i = 0; i < limit; ++i) {
        const Record& r = sorted[i]->data;
        std::cout << (i + 1) << "     " << r.id << "    " << r.code << "    "
                  << r.unlocked_count << "           " << r.title << "\n";
    }
}