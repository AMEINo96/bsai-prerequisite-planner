#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include "linked_list.h"
#include "csv_loader.h"

// Role 1 (Storage): unit tests for LinkedList and the records loader.

static const char* TEMP_FILE = "test_storage_tmp.csv";

static void writeTempFile(const char* contents) {
    std::ofstream out(TEMP_FILE, std::ios::binary);
    assert(out.is_open());
    out << contents;
}

static void testEmptyList() {
    LinkedList list;
    assert(list.isEmpty());
    assert(list.size() == 0);
    assert(list.getHead() == nullptr);
    assert(list.findById(1) == nullptr);
}

static void testInsertKeepsOrder() {
    LinkedList list;
    ListNode* a = list.insert(Record(1, "TEST101", "Course A", 3, 1));
    ListNode* b = list.insert(Record(2, "TEST102", "Course B", 4, 2));

    assert(a != nullptr && b != nullptr);
    assert(list.size() == 2);
    assert(list.getHead() == a);
    assert(a->next == b);
    assert(b->next == nullptr);
}

static void testFindById() {
    LinkedList list;
    list.insert(Record(1, "TEST101", "Course A", 3, 1));
    ListNode* b = list.insert(Record(2, "TEST102", "Course B", 4, 2));

    assert(list.findById(2) == b);
    assert(list.findById(2)->data.code == "TEST102");
    assert(list.findById(99) == nullptr);
}

static void testClearAndReuse() {
    LinkedList list;
    list.insert(Record(1, "TEST101", "Course A", 3, 1));
    list.clear();
    assert(list.isEmpty());
    assert(list.getHead() == nullptr);

    ListNode* node = list.insert(Record(2, "TEST102", "Course B", 4, 2));
    assert(list.getHead() == node);
    assert(list.size() == 1);
}

static void testLoadValidFile() {
    // Includes Windows line endings, a blank line and extra spaces.
    writeTempFile("id,code,title,credit_hours,semester\r\n"
                  "5,CS250,Data Structures,4,3\r\n"
                  "\r\n"
                  " 6 , TEST106 , Course F , 3 , 4 \r\n");
    LinkedList list;
    assert(loadRecordsCSV(TEMP_FILE, list) == 2);
    assert(list.size() == 2);

    ListNode* node = list.findById(5);
    assert(node != nullptr);
    assert(node->data.code == "CS250");
    assert(node->data.title == "Data Structures");
    assert(node->data.credit_hours == 4);
    assert(node->data.semester == 3);
    assert(list.findById(6)->data.title == "Course F");
    std::remove(TEMP_FILE);
}

static void testLoadRejectsDuplicate() {
    writeTempFile("id,code,title,credit_hours,semester\n"
                  "1,TEST101,Original,3,1\n"
                  "1,TEST102,Duplicate,3,1\n");
    LinkedList list;
    assert(loadRecordsCSV(TEMP_FILE, list) == 1);
    assert(list.size() == 1);
    assert(list.findById(1)->data.title == "Original");
    std::remove(TEMP_FILE);
}

static void testLoadRejectsBadRows() {
    writeTempFile("id,code,title,credit_hours,semester\n"
                  "abc,TEST101,Bad ID,3,1\n"
                  "2,TEST102,Too Few,3\n"
                  "3,TEST103,Too,Many,3,1\n"
                  "4,TEST104,Bad Credits,3x,1\n"
                  "5,,No Code,3,1\n"
                  "-6,TEST106,Negative ID,3,1\n"
                  "99999999999999999999,TEST107,Overflow,3,1\n"
                  "8,TEST108,Good Row,3,1\n");
    LinkedList list;
    assert(loadRecordsCSV(TEMP_FILE, list) == 1);
    assert(list.size() == 1);
    assert(list.findById(8) != nullptr);
    std::remove(TEMP_FILE);
}

static void testLoadEmptyAndMissingFile() {
    LinkedList list;
    writeTempFile("id,code,title,credit_hours,semester\n");
    assert(loadRecordsCSV(TEMP_FILE, list) == 0);
    std::remove(TEMP_FILE);

    assert(loadRecordsCSV("no_such_file.csv", list) == -1);
    assert(list.isEmpty());
}

int main() {
    testEmptyList();
    testInsertKeepsOrder();
    testFindById();
    testClearAndReuse();
    testLoadValidFile();
    testLoadRejectsDuplicate();
    testLoadRejectsBadRows();
    testLoadEmptyAndMissingFile();
    std::cout << "[test_storage] All 8 tests passed.\n";
    return 0;
}
