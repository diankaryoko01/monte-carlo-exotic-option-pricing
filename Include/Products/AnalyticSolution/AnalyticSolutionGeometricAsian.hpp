#pragma once
#include "AnalyticSolution.hpp"

// Closed-form benchmark pricer for fixed-strike geometric average asian option
//
// Implementation is for the discrete-time monitoring case with equally space fixing dates,
// accounting for constant volatility till expiry. --> which is the appropriate benchmark for the PathDependentGeometricAsian.
// (based on the work by (Levy, 1997) and (Haug et al, 2003))
//
// Haug presents show the discrete geometric Average Asian can be priced using the following
// Black-Scholes "style" formula (/NOTE: This isnt explicitly given in the book but can be derived be derived via
// put-call parity in a similar way you would do to standard Black-Scholes):
//
//  GeometricAsianCall = S*exp((b_G - r)* T) * N(d1) - X*exp(-r * T)*N(d2)
//  GeometricAsianPut = S*exp((b_G - r)* T) * N(d1) - X*exp(-r * T)*N(d2)
//
// Given:
//  d1 = [ln(S/X) + (b_G + 0.5 * (sigma_G)^2)*T/(sigma_G *sqrt(T))
//  d2 = d1 - (sigma_G)*sqrt(T)
//
// where the geometric-average variance is given be Levy's (1997) formula:
//
// (sigma_G)^2 = (1/n^2 * T)) * [(Σ_{i=1}^n sigma_i^2 * t_i) + 2 * (Σ_{i=1}^{n-1} (n - i) *sigma_i^2 * t_i))]
//
// and Haug provides the adjusted cost of carry formula:
//
// b_G = -(sigma_G)^2/2 + (1/(n*T))[(Σ_{i=1}^n (b - (sigma_i)/2) * t_i]
//
// where t_i = the time of fixing i and sigma_i =  implied global vol for an option at t_i
//
//
// As we used a constant variance for all discrete points with equally spaced time interval in MC Sims we  can assume
// (sigma_i = sigma), with equally spaced intervals (t_i = i*T/n). Thus we can simplify the above formulas for (sigma_G)^2 and
// b_G to the following (and what will be used in the implementation):
//
// (sigma_G)^2 = sigma^2 * (n+1)(2n +1)/6n^2
//
// b_g = b * ((n+1)/ (2n) - sigma ^2 * ((n^2 - 1)/(12 * n^2))
//
//
// Reference:
// From Haug, "The Complete Guide to Option Pricing Formulas" 2nd Edition,
// Section 4.20.1 - Exotic Options - Single Asset - Asian Options - Geometric Average-rate Options
//

class AnalyticSolutionGeometricAsian : public AnalyticSolution
{
public:
    // default constructor and virtual destructor for polymorphism.
    AnalyticSolutionGeometricAsian() = default;
    ~AnalyticSolutionGeometricAsian() = default;

    // adjust shared PriceOption function so the option benchmark solution
    //  is derived from the AnalyticSolutionGeometricAsian formulas
    virtual double PriceOption(const ExoticOption &TheOption,
                               const MarketData &TheMarketData) const override;

private:
    struct GeometricAsianParams
    {

        // variable inputs

        double discountStrike; // S * exp(-r * T)

        // Adjusted quantities

        double discountSpotAdjusted; // S*exp((bG - r)* T)

        double d1Adjusted; //[ln(S/X) + (b_G + 0.5 * (sigma_G)^2)*T/(sigma_G *sqrt(T))
        double d2Adjusted; // d1 - (sigma_G)*sqrt(T)
    };

    // Pricing functions

    static double GeometricAsianCall(const GeometricAsianParams &GAParams);

    static double GeometricAsianPut(const GeometricAsianParams &GAParams);

    // parameter builder
    static GeometricAsianParams BuildParams(double S,
                                            double X,
                                            double r,
                                            double q,
                                            double sigma,
                                            double T,
                                            unsigned int NumberOfDates);
};