#pragma once
#include "AnalyticSolution.hpp"

// Closed-form price for a Down-and-Out barrier option under Black-Scholes
//
// PathDependentBarrier coventions:
//
// SpotValue [i] > Barrier for all i --> Never hits --> pays ThePayOff(SpotValues.back()) at T
// SpotValue[i] <= Barrier --> Barrier hit, knocked out --> Pay Rebate at t_i
// Requires: Spot > Barrier at inception (S > H)
//
//  Formula: Merton (1973) and Reiner & Rubinstein (1991)
//  Reference: Haug " The Complete Guide to Option Pricing Formulas"
//  2nd edition, Chapter  4.17.1 Exotic Options - Single Asset - Barrier Options - Standard Barrier Options
//
//
//  Implmentation is structured to mirror the textbook exactly.
//  MRR defines six building block for barrier opitions A-F (MRR Params below)
//  Each barrier variant is then a simple combination of those terms:
//
//  Down-and-out call (S > H):
//
//  cdo(X >= H) = A - C + F [eta = 1, phi = 1]
//  cdo(X < H) = B - D + F [eta = 1, phi = 1]
//
//  Down-and-out call (S > H):
//
//  pdo(X >= H) = A - B + C - D + F [eta = 1, phi = -1]
//  pdo(X < H) = F [eta = 1, phi = -1]
//
//
//  Application of BGK Shift (Broadie,Glasserman and Kou, 1995)
//  Reference = Haug 4.17.6 - Exotic Options - Single Asset - Barrier Options - Discrete Barrier Options
//
//  Replacing H with H_D = H * exp( - beta * sigma * sqrt(T / N )) to approximate discrete-monitoring price from continuous
//  monitoring formula
//
//  Why this is used?
//
//  PathDependentBarrier check SpotValues[i] <= Barrier only at N discrete LookAtTimes
//  Between dates the GBM path can break the barrier and recover - breaks likes these are caught with continuous monitoring but not discrete
//  Hence discrete products knock out LESS often --> worth more than continuous prices.
//  MC will coverge to the discrete price no matter how many paths that are run.
//
//  Since we are using this to benchmark PathDependentBarrier the shift is automatically applied when NumberOfDates > 0
//  Set NumberOfDates = 0, if you want to check the pure continuous-monitoring price (for analysis and test verification).

class AnalyticSolutionBarrier : public AnalyticSolution
{
public:
    // default constructor and virtual destructor for polymorphism.
    AnalyticSolutionBarrier() = default;
    ~AnalyticSolutionBarrier() = default;

    // adjust shared PriceOption function so the option benchmark solution
    //  is derived from the AnalyticSolutionBarrier formulas
    virtual double PriceOption(const ExoticOption &TheOption,
                               const MarketData &TheMarketData) const override;

private:
    // MRRParams
    //
    // All precomputed scalars required by MRR's A-F term, group into a struct
    // For simplicity below is the mapping for Haug notation to the member variables for verification:
    //
    // S *exp((b-r)*T) = S*exp(-qT) --> discountSpot
    // X --> discountStrike
    // (H/S)^(2*mu+2) -->SpotWeight --> Spot weight in C and D
    // (H/S)^(2* mu) --> StrikeWeight --> Strike weight in C and D
    // x1
    // y1
    // z
    // sigma * sqrt(T) = VolSqrtT
    // eta --> eta  (+1 for down-and-out barrier)
    // phi --> phi   (+1 = call, -1 = put)

    struct MRRParams
    {
        double discountSpot;
        double discountStrike;
        double SpotWeight;
        double StrikeWeight;
        double x1;
        double x2;
        double y1;
        double y2;
        double z;
        double svt;
        double mu;
        double lambda;
        double H;
        double S;
        double R;
        int eta;
        int phi;
    };

    // MRR building block A-F

    static double FactorA(const MRRParams &MRRParams);
    static double FactorB(const MRRParams &MRRParams);
    static double FactorC(const MRRParams &MRRParams);
    static double FactorD(const MRRParams &MRRParams);
    static double FactorE(const MRRParams &MRRParams);
    static double FactorF(const MRRParams &MRRParams); // rebate term; no exp^(-rT)

    // Down-And-Out Call and DownAndOut Put function based on MRR's building block about

    static double DownAndOutCall(const MRRParams &MRRParams);

    static double DownAndOutPut(const MRRParams &MRRParams);

    // MRR parameter constructor - adjust this to be consistent with file

    static MRRParams BuildParams(double S, double X, double H, double R,
                                 double r, double q, double sigma, double T,
                                 bool isCall);

    // Scalar helpers to make calculation easier and improve code readability

    // mu = (b - 0.5 * sigma ^ 2)/ sigma ^ 2 - where b = r - q (cost of carry)

    static double BarrierMu(double b, double sigma);

    // lambda = sqrt(mu^2 + 2*r / sigma ^ 2)
    // r is embedded here so TermF already gives the PV of the
    // rebate paid at the first-passage time with no extra exp(-r * T)

    static double BarrierLambda(double b, double sigma, double r);

    // BGKShift - discrete-monitoring correction term
    // H_D = H * exp(sign * beta * sigma * sqrt(deltat)), beta is approx 0.5826
    // Called internally by PriceOption when NumberOfDates > 0
    // sign = -1 for a down-and-out barrier (shifts H downwards)

    static double BGKShift(double H, double sigma, double dt, int sign = -1);
};