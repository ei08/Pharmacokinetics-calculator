// pk_storage.h  -  dynamic array of test runs (pointers, new/delete) + saving/loading to a file
#pragma once
#include <string>
#include "pk_types.h"

const std::string DB_FILE   = "pk_records.txt";
const std::string DB_HEADER = "PKv2";

void addRun(TestRun *&runs, int &count, int &capacity, const TestRun &t);   // grows the array when full
void deleteRun(TestRun *runs, int &count, int idx);                          // removes one run
bool saveRecords(const TestRun *runs, int count);                            // false if the file can't be written
void loadRecords(TestRun *&runs, int &count, int &capacity);
