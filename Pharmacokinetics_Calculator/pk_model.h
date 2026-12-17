// pk_model.h  -  the one-compartment maths and analysis (no cin/cout, so any UI can use it)
#pragma once
#include <string>
#include "pk_types.h"

double eliminationConstant(double halfLife);
double singleDose(double dose, double Vd, double k, double t);
double concentrationAt(const Drug &d, const Regimen &r, double t);   // superposition
int    simulate(const Drug &d, const Regimen &r, double tEnd, double *times, double *conc);
void   buildRegimen(const TestRun &t, Regimen &r);
double simulationEnd(const TestRun &t);

Result analyze(const Drug &d, const Regimen &r, const double *times,
               const double *conc, int npts, double interval);
void   analyzeRun(TestRun &t);          // fills t.res (and Vd, k) from the inputs

std::string statusText(Status s);
double score(const TestRun &t);         // used to compare runs

// Checks every input of a run. Returns false and fills 'err' with a message if something is wrong.
bool validateRun(const TestRun &t, std::string &err);
