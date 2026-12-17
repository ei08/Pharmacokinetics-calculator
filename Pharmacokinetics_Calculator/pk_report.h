// pk_report.h  -  builds report text as std::string (console prints it, Qt shows it in a text box)
#pragma once
#include <string>
#include "pk_types.h"

std::string buildReport(const TestRun &t);
std::string buildComparison(const TestRun &A, const TestRun &B,
                            const std::string &labelA, const std::string &labelB);  // e.g. "Run #1", "Run #2"
std::string runSummaryLine(const TestRun &t, int number);                       // one line for a list
