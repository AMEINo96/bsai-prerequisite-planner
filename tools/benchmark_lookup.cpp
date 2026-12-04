#include <chrono>
#include <cstdio>
#include <iostream>
#include "linked_list.h"
#include "hash_table.h"
#include "csv_loader.h"

// Role 2 (Validation & Lookup): Hash-vs-linear-scan timing comparison.
//
// For several dataset sizes N it builds a LinkedList and a HashTable that index
// the same nodes, then times the same set of lookups on both. Lookups are
// spread evenly over the stored IDs (average case for a linear scan), and a
// separate pass times lookups of IDs that do not exist (worst case for a scan).

typedef std::chrono::steady_clock Clock;

static double nanosSince(const Clock::time_point& start) {
    return static_cast<double>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - start).count());
}

// Picks the ID to look up on round i: evenly spread over 1..n.
static int hitId(int i, int lookups, int n) {
    return 1 + static_cast<int>((static_cast<long long>(i) * n) / lookups);
}

int main() {
    const int sizes[] = {50, 200, 1000, 5000, 20000, 50000};
    const int sizeCount = static_cast<int>(sizeof(sizes) / sizeof(sizes[0]));
    const int LOOKUPS = 2000;

    std::cout << "HashTable vs LinkedList linear-scan lookup benchmark\n";
    std::cout << LOOKUPS << " lookups per test; times are average ns per lookup.\n\n";
    std::printf("%8s | %-9s | %12s | %12s | %9s\n",
                "N", "lookup", "list scan", "hash table", "speedup");
    std::printf("---------+-----------+--------------+--------------+----------\n");

    long long checksum = 0; // consumes results so the compiler cannot drop the loops

    for (int s = 0; s < sizeCount; ++s) {
        const int n = sizes[s];

        LinkedList list;
        HashTable table(n * 2 + 1);
        for (int id = 1; id <= n; ++id) {
            ListNode* node = list.insert(Record(id, "BENCH", "Benchmark course", 3, 1));
            table.insert(id, node);
        }

        for (int pass = 0; pass < 2; ++pass) {
            const bool hits = (pass == 0);

            Clock::time_point start = Clock::now();
            for (int i = 0; i < LOOKUPS; ++i) {
                int id = hits ? hitId(i, LOOKUPS, n) : n + 1 + i;
                ListNode* found = list.findById(id);
                checksum += (found != nullptr) ? found->data.id : -1;
            }
            double listNs = nanosSince(start) / LOOKUPS;

            start = Clock::now();
            for (int i = 0; i < LOOKUPS; ++i) {
                int id = hits ? hitId(i, LOOKUPS, n) : n + 1 + i;
                ListNode* found = table.findById(id);
                checksum += (found != nullptr) ? found->data.id : -1;
            }
            double hashNs = nanosSince(start) / LOOKUPS;

            if (hashNs < 1.0) {
                hashNs = 1.0; // clock resolution floor, avoids dividing by zero
            }
            std::printf("%8d | %-9s | %12.1f | %12.1f | %8.1fx\n",
                        n, hits ? "existing" : "missing", listNs, hashNs, listNs / hashNs);
        }
    }

    std::cout << "\n(checksum " << checksum << ")\n";
    std::cout << "Linear scan is O(N) per lookup; the chaining hash table is O(1) on average.\n";
    return 0;
}
