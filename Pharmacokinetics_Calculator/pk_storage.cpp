#include "pk_storage.h"
#include "pk_model.h"
#include <fstream>
using namespace std;

// Adds a run, growing the array when it is full
void addRun(TestRun *&runs, int &count, int &capacity, const TestRun &t) {
    if (count == capacity) {
        int newCap = capacity * 2;
        TestRun *bigger = new TestRun[newCap];
        for (int i = 0; i < count; i++)
            *(bigger + i) = *(runs + i);
        delete[] runs;
        runs = bigger;
        capacity = newCap;
    }
    *(runs + count) = t;
    count++;
}

// Removes the run at index idx by shifting the later ones back
void deleteRun(TestRun *runs, int &count, int idx) {
    for (TestRun *p = runs + idx; p < runs + count - 1; p++)
        *p = *(p + 1);
    count--;
}

bool saveRecords(const TestRun *runs, int count) {
    ofstream out(DB_FILE.c_str());
    if (!out) return false;
    out << DB_HEADER << "\n";
    out << count << "\n";
    for (int i = 0; i < count; i++) {
        const TestRun *p = runs + i;
        out << p->drug.name << "\n";
        out << p->drug.halfLife << " " << p->drug.VdPerKg << " "
            << p->drug.mec << " " << p->drug.mtc << " "
            << p->dose << " " << p->numDoses << " " << p->interval << "\n";
        out << p->patient.name << "\n";
        out << p->patient.age << " " << p->patient.weight << "\n";
    }
    out.close();
    return true;
}

void loadRecords(TestRun *&runs, int &count, int &capacity) {
    ifstream in(DB_FILE.c_str());
    if (!in) return;                       // no file yet: start empty
    string header;
    getline(in, header);
    if (header != DB_HEADER) return;       // old file format: ignore it
    int n;
    in >> n;
    in.ignore(1000, '\n');
    for (int i = 0; i < n; i++) {
        TestRun t;
        getline(in, t.drug.name);
        in >> t.drug.halfLife >> t.drug.VdPerKg >> t.drug.mec >> t.drug.mtc
           >> t.dose >> t.numDoses >> t.interval;
        in.ignore(1000, '\n');
        getline(in, t.patient.name);
        in >> t.patient.age >> t.patient.weight;
        in.ignore(1000, '\n');
        if (in.fail()) break;
        analyzeRun(t);                     // recalculate the results
        addRun(runs, count, capacity, t);
    }
    in.close();
}
