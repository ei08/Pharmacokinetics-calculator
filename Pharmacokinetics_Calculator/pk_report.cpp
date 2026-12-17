#include "pk_report.h"
#include "pk_model.h"
#include <sstream>
#include <iomanip>
using namespace std;

string buildReport(const TestRun &t) {
    const Result &res = t.res;
    ostringstream o;
    o << fixed << setprecision(3);
    o << "========== ANALYSIS REPORT: " << t.drug.name << " ==========\n";
    o << "Patient                : " << t.patient.name << " (age " << t.patient.age
      << ", " << t.patient.weight << " kg)\n";
    o << "Dose                   : " << t.dose << " mg (" << t.dose / t.patient.weight
      << " mg/kg) x " << t.numDoses;
    if (t.numDoses > 1) o << " every " << t.interval << " h";
    o << "\n";
    o << "Half-life / Vd         : " << t.drug.halfLife << " h / " << t.drug.Vd
      << " L (" << t.drug.VdPerKg << " L/kg)\n";
    o << "Window (MEC - MTC)     : " << t.drug.mec << " - " << t.drug.mtc << " mg/L\n";
    o << "Elimination constant k : " << t.drug.k << " /h\n";
    o << "Peak concentration     : " << res.cmax << " mg/L\n";
    o << "Time of peak (tmax)    : " << res.tmax << " h\n";
    o << "Trough concentration   : " << res.cmin << " mg/L\n";
    o << "AUC                    : " << res.auc << " mg*h/L\n";
    o << "Time in window         : " << res.pctInWindow << " %\n";
    o << "Accumulation ratio R   : " << res.accumulation << "\n";
    o << "Approx. steady state   : " << res.stTime << " h\n";
    o << "Overall status         : " << statusText(res.status) << "\n";
    o << "\n--- Flags ---\n";
    if (res.flagCount == 0)
        o << "No problems detected.\n";
    for (int i = 0; i < res.flagCount; i++)
        o << "* " << res.flags[i] << "\n";
    return o.str();
}

string buildComparison(const TestRun &A, const TestRun &B, const string &labelA, const string &labelB) {
    ostringstream o;
    o << fixed << setprecision(3) << left;
    o << setw(22) << "" << setw(20) << labelA << setw(20) << labelB << "\n";
    o << setw(22) << "Drug"         << setw(20) << A.drug.name.substr(0, 18) << setw(20) << B.drug.name.substr(0, 18) << "\n";
    o << setw(22) << "Patient"      << setw(20) << A.patient.name.substr(0, 18) << setw(20) << B.patient.name.substr(0, 18) << "\n";
    o << setw(22) << "Age (years)"  << setw(20) << A.patient.age    << setw(20) << B.patient.age    << "\n";
    o << setw(22) << "Weight (kg)"  << setw(20) << A.patient.weight << setw(20) << B.patient.weight << "\n";
    o << setw(22) << "Vd (L)"       << setw(20) << A.drug.Vd        << setw(20) << B.drug.Vd        << "\n";
    o << setw(22) << "Dose (mg)"    << setw(20) << A.dose           << setw(20) << B.dose           << "\n";
    o << setw(22) << "Dose (mg/kg)" << setw(20) << A.dose / A.patient.weight << setw(20) << B.dose / B.patient.weight << "\n";
    o << setw(22) << "Doses"        << setw(20) << A.numDoses       << setw(20) << B.numDoses       << "\n";
    o << setw(22) << "Interval (h)" << setw(20) << A.interval       << setw(20) << B.interval       << "\n";
    o << setw(22) << "Peak (mg/L)"  << setw(20) << A.res.cmax       << setw(20) << B.res.cmax       << "\n";
    o << setw(22) << "Peak time (h)"<< setw(20) << A.res.tmax       << setw(20) << B.res.tmax       << "\n";
    o << setw(22) << "Trough (mg/L)"<< setw(20) << A.res.cmin       << setw(20) << B.res.cmin       << "\n";
    o << setw(22) << "AUC"          << setw(20) << A.res.auc        << setw(20) << B.res.auc        << "\n";
    o << setw(22) << "Time in window %" << setw(20) << A.res.pctInWindow << setw(20) << B.res.pctInWindow << "\n";
    o << setw(22) << "Accumulation R"   << setw(20) << A.res.accumulation << setw(20) << B.res.accumulation << "\n";
    o << setw(22) << "Status" << setw(20) << statusText(A.res.status) << setw(20) << statusText(B.res.status) << "\n";
    o << setw(22) << "Number of flags"  << setw(20) << A.res.flagCount << setw(20) << B.res.flagCount << "\n";

    double sa = score(A), sb = score(B);
    o << "\nVerdict: ";
    if (sa == sb)
        o << "both runs perform about equally.\n";
    else if (sa > sb)
        o << labelA << " is better"
          << (B.res.status == TOXIC ? " (the other run reaches toxic levels)" : " (more time in the therapeutic window)")
          << ".\n";
    else
        o << labelB << " is better"
          << (A.res.status == TOXIC ? " (the other run reaches toxic levels)" : " (more time in the therapeutic window)")
          << ".\n";
    return o.str();
}

string runSummaryLine(const TestRun &t, int number) {
    ostringstream o;
    o << number << ". " << t.drug.name << " - " << t.patient.name << " ("
      << fixed << setprecision(1) << t.patient.weight << " kg): "
      << setprecision(0) << t.dose << " mg x " << t.numDoses;
    if (t.numDoses > 1) o << " every " << setprecision(1) << t.interval << " h";
    o << " [" << statusText(t.res.status) << "]";
    return o.str();
}
