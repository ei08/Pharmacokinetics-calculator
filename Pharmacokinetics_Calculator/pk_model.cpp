#include "pk_model.h"
#include <cmath>
#include <algorithm>
using namespace std;

double eliminationConstant(double halfLife) {
    return log(2.0) / halfLife;
}

// C(t) = (D/Vd) * e^(-k t)
double singleDose(double dose, double Vd, double k, double t) {
    if (t < 0) return 0;
    return (dose / Vd) * exp(-k * t);
}

// superposition: add the contribution of every dose already given
double concentrationAt(const Drug &d, const Regimen &r, double t) {
    double total = 0;
    for (int i = 0; i < r.n; i++) {
        if (r.time[i] <= t)
            total += singleDose(r.amount[i], d.Vd, d.k, t - r.time[i]);
    }
    return total;
}

// fills the arrays and returns the number of points
int simulate(const Drug &d, const Regimen &r, double tEnd, double *times, double *conc) {
    double dt = tEnd / (MAX_PTS - 1);
    int npts = 0;
    for (int i = 0; i < MAX_PTS; i++) {
        double t = i * dt;
        *(times + i) = t;
        *(conc + i)  = concentrationAt(d, r, t);
        npts++;
    }
    return npts;
}

void buildRegimen(const TestRun &t, Regimen &r) {
    r.n = t.numDoses;
    for (int i = 0; i < r.n; i++) {
        r.amount[i] = t.dose;
        r.time[i]   = i * t.interval;
    }
}

double simulationEnd(const TestRun &t) {
    return (t.numDoses - 1) * t.interval + max(t.interval, 3.0 * t.drug.halfLife);
}

Result analyze(const Drug &d, const Regimen &r, const double *times,
               const double *conc, int npts, double interval) {
    Result res;
    res.flagCount = 0;

    // peak and peak time
    res.cmax = *conc;
    res.tmax = *times;
    for (int i = 1; i < npts; i++) {
        if (*(conc + i) > res.cmax) {
            res.cmax = *(conc + i);
            res.tmax = *(times + i);
        }
    }
    // for an IV bolus the peak is exactly at a dose time, so checking that
    for (int i = 0; i < r.n; i++) {
        double c = concentrationAt(d, r, r.time[i]);
        if (c > res.cmax) {
            res.cmax = c;
            res.tmax = r.time[i];
        }
    }

    // trough: just before the last dose (or at the end for a single dose)
    if (r.n > 1) res.cmin = concentrationAt(d, r, r.time[r.n - 1] - 1e-9);
    else         res.cmin = *(conc + npts - 1);

    // AUC (trapezoidal rule)
    res.auc = 0;
    for (int i = 1; i < npts; i++)
        res.auc += (*(conc + i) + *(conc + i - 1)) / 2.0 *
                   (*(times + i) - *(times + i - 1));

    // time inside the therapeutic window
    int inside = 0;
    for (int i = 0; i < npts; i++)
        if (*(conc + i) >= d.mec && *(conc + i) <= d.mtc) inside++;
    res.pctInWindow = 100.0 * inside / npts;

    res.accumulation = 1.0 / (1.0 - exp(-d.k * interval));
    res.stTime = 5.0 * d.halfLife;

    // status
    if (res.cmax > d.mtc)      res.status = TOXIC;
    else if (res.cmax < d.mec) res.status = SUBTHERAPEUTIC;
    else                       res.status = THERAPEUTIC;

    // flags
    if (res.cmax > d.mtc)
        res.flags[res.flagCount++] = "UNSAFE: peak concentration exceeds the toxic level (MTC).";
    if (res.cmax < d.mec)
        res.flags[res.flagCount++] = "INEFFECTIVE: concentration never reaches the effective level (MEC).";
    if (r.n > 1 && res.cmin < d.mec && res.cmax >= d.mec)
        res.flags[res.flagCount++] = "INEFFICIENT: trough falls below MEC, so effect is lost between doses.";
    if (res.pctInWindow < 50.0 && res.cmax >= d.mec)
        res.flags[res.flagCount++] = "INEFFICIENT: under 50% of the time is spent in the therapeutic window.";
    if (r.n > 1 && res.accumulation > 3.0)
        res.flags[res.flagCount++] = "WARNING: high accumulation (R > 3). Interval is short relative to half-life.";

    return res;
}

// runs the whole simulation for a TestRun and stores the results in it
void analyzeRun(TestRun &t) {
    t.drug.Vd = t.drug.VdPerKg * t.patient.weight;
    t.drug.k  = eliminationConstant(t.drug.halfLife);
    Regimen r;
    buildRegimen(t, r);

    double *times = new double[MAX_PTS];
    double *conc  = new double[MAX_PTS];

    int npts = simulate(t.drug, r, simulationEnd(t), times, conc);
    t.res = analyze(t.drug, r, times, conc, npts, t.interval);

    delete[] times;
    delete[] conc;
}

string statusText(Status s) {
    switch (s) {
        case SUBTHERAPEUTIC: return "SUBTHERAPEUTIC";
        case THERAPEUTIC:    return "THERAPEUTIC";
        case TOXIC:          return "TOXIC";
    }
    return "UNKNOWN";
}

// -1 = toxic (worst), otherwise the time in the therapeutic window
double score(const TestRun &t) {
    if (t.res.status == TOXIC) return -1.0;
    return t.res.pctInWindow;
}

bool validateRun(const TestRun &t, string &err) {
    if (t.patient.age < 0 || t.patient.age > 120)
        { err = "Age must be between 0 and 120."; return false; }
    if (t.patient.weight < 0.5 || t.patient.weight > 300)
        { err = "Weight must be between 0.5 and 300 kg."; return false; }
    if (t.drug.halfLife <= 0)
        { err = "Half-life must be greater than 0."; return false; }
    if (t.drug.VdPerKg <= 0)
        { err = "Volume of distribution must be greater than 0."; return false; }
    if (t.drug.mec <= 0)
        { err = "MEC must be greater than 0."; return false; }
    if (t.drug.mtc <= t.drug.mec)
        { err = "MTC must be greater than MEC."; return false; }
    if (t.dose <= 0)
        { err = "Dose must be greater than 0."; return false; }
    if (t.numDoses < 1 || t.numDoses > MAX_DOSES)
        { err = "Number of doses must be from 1 to 50."; return false; }
    if (t.numDoses > 1 && t.interval <= 0)
        { err = "Dosing interval must be greater than 0."; return false; }
    return true;
}
