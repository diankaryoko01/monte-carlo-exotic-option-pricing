#pragma once
#include "AnalyticSolution.hpp"
#include <vector>

// benchmark approximation for fixed-strike average-rate arthimetic Asian options under Black-Scholes
//
// NOTE: unlike the geometric Asian, the arthimetic Asian option does not have a simple exact closed-form solution
// This class therefore implements a discrete-fixing lognomral moment matching approximation (based on the work by Levy (1997) and Haug et al. (2003))
// as the benchmark solution to compare the MC Simulation results of PathDependentArithmeticAsian.
//
// NOTE: We will be apply in the assumption of fixed spaced fixing dates and constant r, q and sigma
// which should align with the MC simulation for PathDependentAsian.
//
// The approximation Haug has described is as follows:
//
// c_A = e^(-rT) [ F_A N(d1) - X(d2)]
// p_A = e^(-rT) [ X N(-d2) - F_A(-d1)]
//
// where:
//
// d1 = [ln(F_A/X) +  0.5 * ((sigma_A)^2)*T/(sigma_A *sqrt(T))
// d2 = d1 - (sigma_A)*sqrt(T)
//
// sigma_A = sqrt([Ln(E[A_T^2]) -2Ln(E[A_T])]/T)
//
// with F_A = E[A_T]
//
// Haug writes the arithmetic-average approximation in terms of, t1 = first fixing time, h  = spacing between consecutive fixing dates
// so that the averaging schedule is: t1, t1 + h, ..., t1 + (n - 1)h = T.
//
// In this implementation we use the "0 weeks elapsed" convention, so the first fixing is taken at inception: t1 = 0, h  = T / (n - 1)   for n > 1.
//
// The first and second moments are the implemented directly from Haug's discrete arithmetic-average formulas
//
// References:
// From Haug, "The Complete Guide to Option Pricing Formulas" 2nd Edition,
// Section 4.20.3 - Exotic Options - Single Asset - Asian Options - Discrete Arithmetic Average-Rate Options

class AnalyticSolutionArithmeticAsian : public AnalyticSolution
{
public:
    // default constructor and virtual destructor for polymorphism.
    AnalyticSolutionArithmeticAsian() = default;
    ~AnalyticSolutionArithmeticAsian() = default;

    // adjust shared PriceOption function so the option benchmark solution
    // is derived from the AnalyticSolutionArithmeticAsian formulas
    virtual double PriceOption(const ExoticOption &TheOption,
                               const MarketData &TheMarketData) const override;

private:
    struct ArithmeticAsianParams
    {

        // variable inputs

        double X; // fixed strike
        double r; // interestRate
        double T; // expiry

        // Derived quantities (keeping in line wit Haug's notation)

        double discountFactor;

        double t1;     // first oberservation time
        double h;      // spacing between fixing dates
        double FA;     // F_A = E[A_T]
        double EA2;    // E[A_T^2]
        double SigmaA; // sigma_A
        double d1;
        double d2;
    };

    // Pricing functions

    static double ArithmeticAsianCall(const ArithmeticAsianParams &AAParams);

    static double ArithmeticAsianPut(const ArithmeticAsianParams &AAParams);

    // parameter builder
    static ArithmeticAsianParams BuildParams(double S,
                                             double X,
                                             double r,
                                             double q,
                                             double sigma,
                                             double T,
                                             unsigned int NumberOfDates);

    // Haug moment formulas

    static double ExpectedArithmeticAverage(double S,
                                            double b,
                                            double t1,
                                            double h,
                                            unsigned int NumberOfDates);

    static double ExpectedArithmeticAverageSquared(double S,
                                                   double b,
                                                   double sigma,
                                                   double t1,
                                                   double h,
                                                   unsigned int NumberOfDates);
};