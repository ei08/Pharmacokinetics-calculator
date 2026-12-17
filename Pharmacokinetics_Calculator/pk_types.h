// pk_types.h  -  shared constants, enum and structs (no code, no input/output)
#pragma once
#include <string>

const int MAX_DOSES = 50;
const int MAX_PTS   = 5000;

enum Status { SUBTHERAPEUTIC, THERAPEUTIC, TOXIC };

struct Patient {
    std::string name;   // name or ID
    int    age;         // years
    double weight;      // kg
};

struct Drug {
    std::string name;
    double VdPerKg;     // L/kg
    double Vd;          // total L for this patient = VdPerKg * weight
    double halfLife;    // hours
    double k;           // elimination constant, 1/h
    double mec;         // min effective concentration, mg/L
    double mtc;         // min toxic concentration, mg/L
};

struct Regimen {
    int    n;
    double amount[MAX_DOSES];   // mg
    double time[MAX_DOSES];     // hours
};

struct Result {
    double cmax, tmax, cmin, auc;
    double pctInWindow;
    double accumulation;
    double stTime;              // steady state time
    Status status;
    int    flagCount;
    std::string flags[6];
};

// Inputs are saved, results are recalculated when loaded
struct TestRun {
    Patient patient;
    Drug    drug;
    double  dose;               // total mg per administration
    int     numDoses;
    double  interval;           // hours
    Result  res;
};
