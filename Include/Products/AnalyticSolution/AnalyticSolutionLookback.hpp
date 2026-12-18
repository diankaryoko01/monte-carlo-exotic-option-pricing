#pragma once
#include "AnalyticSolution.hpp"

// Close-form benchmark pricer for Fixed Strike lookback option under Black-Scholes
//
// Note the is a continous-time formula as there does not exist a closed-form solution for discrete-monitoring.
// Hence we greater deviations from this benchmark result by PathDependentLookback in comparison to other Option products.
//
// PathDependentLookback computes its payoff using the extremeValue which is either
// the path minimum (UseMin = true) or path maximum (UseMin = false) so:
//
// Call + UseMin = false --> (when !IsCall is used in ExoticOption CreatePayOff()) --> max(S_max - X, 0) fixed-strike lookback call
// Put + UseMin = true --> ( when !IsCall is used in ExoticOption CreatePayOff()) --> max(X - Smin, 0) fixed-strike lookback put
//
// Reference:
// Conze & Viswanthan (1991)
// From Haug, "The Complete Guide to Option Pricing Formulas" 2nd Edition,
// Section 4.15.2 - Exotic Options - Single Asset - Lookback Options - Fixed-Strike Lookback Options

class AnalyticSolutionLookback : public AnalyticSolution
{
public:
    // default constructor and virtual destructor for polymorphism.
    AnalyticSolutionLookback() = default;
    ~AnalyticSolutionLookback() = default;

    // adjust shared PriceOption function so the option benchmark solution
    //  is derived from the AnalyticSolutionLookback formulas
    virtual double PriceOption(const ExoticOption &TheOption,
                               const MarketData &TheMarketData) const override;

private:
    // Lookback Params
    //
    //  All scalars are pre-computed in BuildParams and shared across both pricing branches
    //  Haug notation --> member names:
    //
    //  b = r - q (cost-of-carry) --> b
    //  S * exp((b-r) * T) = S * exp(-qT) --> discountSpot
    //  sigma * sqrt(T) --> svt
    //  exp(b*T) --> ebT
    //
    //  Standard Case (X > S_max for a call OR X < Smin for put):
    //
    //  d1 = [Ln(S/X) + (b + sigma ^2/2) *T] / svt --> d1
    //  d2 = d1 - svt --> d2
    //  (S/X) ^ (-2b/ sigma ^2) --> RatioFixPower
    //
    //  Breached-Strike Case (X <= S_max for call OR X >= S_min for put):
    //
    //  e1/f1 = [ln(S/S_(max/min)) + (b + sigma^2/2)*T]/svt --> e1/f1
    //  e2/f2 = e1/f1 - svt --> e2/f2
    //  (S/S_(max OR min))^(-2b/sigma^2) ---> RatioExtremePower
    //

    struct LookbackParams
    {
        // variable inputs
        double S;
        double SExtreme; // S_max(call) or S_min (put) --> running extreme
        double X;        // fixed strike
        double r;        // interestRate
        double b;        // cost of carry  = r - q
        double sigma;    // volatility
        double T;        // expiry

        // Scalars formulas

        double svt;            // sigma *sqrt(T) VolSqrtT
        double discountSpot;   // S * exp(-q * T)
        double discountStrike; // S * exp(-r * T)
        double ebT;            // exp(b * T)

        // Standard Case quantities
        double d1;
        double d2;
        double RatioFixPower;

        // Breached strike Case quantities
        double eORf1; // same formula shape as d1 except with ln(S/Smax) or Ln(Smin) (e or f)
        double eORf2;
        double RatioExtremePower;
    };

    // Pricing functions

    // Fixed-strike Lookback call - accounts for both standard and breached Cases
    static double FixStrikeLookbackCall(const LookbackParams &LBParams);

    // Fixed-strike Lookback  put - accounts for both standard and breached Cases
    static double FixStrikeLookbackPut(const LookbackParams &LBParams);

    // Shared reflection term
    //
    //  Both call and put fixed lookback shares the same algebraic structure for the convexity (reflection) term
    //  The sign coventions differ only in which argument the are passes into the function.
    //
    //  if b != 0 : Se^(-rT) * (sigma^2/ (2b) * (-desityWeight *N(reflectedProb) + e^(bT) * N(carryProb))
    //
    //  if b == 0 Returns 0 - when there is no cost of carry the correction vanishes and the formula reduces to standard Black-Scholes
    //
    //  densityWeight: (S/RefCase) ^ (-2b/sigma ^2) - rescales the prob. mass to account for the extreme-value distribution
    //                 RefCase = X for standard Case
    //                 RefCase = S_extreme (i.e. S_min OR S_max) in the breached-strike Case
    //
    //  reflectedProb: d1 or e1, shifted by +/- (2b/sigma)*sqrt(T). Feeds N(.) for the prob. weight of paths refelcted
    //                 reflected back across the reference levels, signed based on whether pricing a call or put
    //
    //  carryProb:      d1 or e1, signed based on whether it is a call or put. Feeds N(.) for the prob. weight under the cost-of-carry measure.

    static double ReflectionTerm(const LookbackParams &LBParams,
                                 double densityWeight,
                                 double reflectedProb,
                                 double carryProb);

    // Parameter builder

    static LookbackParams BuildParams(double S,
                                      double X,
                                      double SExtreme,
                                      double r,
                                      double q,
                                      double sigma,
                                      double T);
};
