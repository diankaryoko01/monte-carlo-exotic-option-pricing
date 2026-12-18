#include "../../../Include/Products/AnalyticSolution/AnalyticSolutionArithmeticAsian.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <iostream>

// AnalyticSolutionArithmeticAsian
//
// benchmark approximation for fixed-strike average-rate arthimetic Asian options using
// Haug's doscrete arithmetic Asian approximation
//
// Notation follows Haug Section 4.20.3:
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
// Which is implemented directly into the explicit closed-form expressions
// for E[A_T] and E[A_T^2] --> This class implements those formulas directly.

double AnalyticSolutionArithmeticAsian::PriceOption(const ExoticOption &TheOption,
                                                    const MarketData &TheMarketData) const
{
    const ExoticOption::OptionInfo TheOptionInfo = GetOptionInfo(TheOption);

    // Input Validation Check
    if (TheOptionInfo.Type != ExoticOption::ProductType::ArithmeticAsian)
    {

        std::cerr << "AnalyticSolutionAsianArithmetic: Option must be AsianArithmetic." << std::endl;
        throw std::invalid_argument("AnalyticSolutionAsianArithmetic: Option must be AsianArithmetic.");
    }
    if (TheOptionInfo.Strike <= 0.0 || TheOptionInfo.Expiry <= 0.0 || TheOptionInfo.NumberOfDates <= 0.0 || TheMarketData.Spot <= 0.0 || TheMarketData.Volatility <= 0.0)
    {
        std::cerr << "AnalyticalSolutionAsianArithmetic: Strike,Expiry,NumberOfDates, Spot and Volatility must be > 0." << std::endl;
        throw std::invalid_argument("AnalyticalSolutionAsianArithmetic: Strike,Expiry,NumberOfDates, Spot and Volatility must be > 0.");
    }

    const double S = TheMarketData.Spot;
    const double r = TheMarketData.InterestRate;
    const double q = TheMarketData.DividendYield;
    const double sigma = TheMarketData.Volatility;
    const double T = TheOptionInfo.Expiry;
    const double X = TheOptionInfo.Strike;
    const unsigned int n = TheOptionInfo.NumberOfDates;

    const ArithmeticAsianParams AAParams = BuildParams(S, X, r, q, sigma, T, n);

    if (TheOptionInfo.IsCall)
    {
        return ArithmeticAsianCall(AAParams);
    }

    else
    {
        return ArithmeticAsianPut(AAParams);
    }
}

// Fixed-strike arthimetic Asian call
//
// Haug discrete Asian approx:
//
//// c_A = e^(-rT) [ F_A N(d1) - X(d2)]

double AnalyticSolutionArithmeticAsian::ArithmeticAsianCall(const ArithmeticAsianParams &AAParams)
{
    return AAParams.discountFactor * (AAParams.FA * NormalCDF(AAParams.d1) - AAParams.X * NormalCDF(AAParams.d2));
}

// Fixed-strike arthimetic Asian call
//
// Haug discrete Asian approx:
//
// p_A = e^(-rT) [ X N(-d2) - F_A(-d1)]

double AnalyticSolutionArithmeticAsian::ArithmeticAsianPut(const ArithmeticAsianParams &AAParams)
{
    return std::exp(-AAParams.r * AAParams.T) * (AAParams.X * NormalCDF(-AAParams.d2) - AAParams.FA * NormalCDF(-AAParams.d1));
}

// Parameter builder

AnalyticSolutionArithmeticAsian::ArithmeticAsianParams
AnalyticSolutionArithmeticAsian::BuildParams(double S,
                                             double X,
                                             double r,
                                             double q,
                                             double sigma,
                                             double T,
                                             unsigned int NumberOfDates)
{

    ArithmeticAsianParams AAParams;

    AAParams.X = X;
    AAParams.r = r;
    AAParams.T = T;

    AAParams.discountFactor = DiscountFactor(r, T);

    if (NumberOfDates == 1)
    {
        AAParams.t1 = 0.0; // First observation starts from inception (0.0)
        AAParams.h = T;
    }
    else
    {
        AAParams.t1 = 0.0; // First observation starts from inception (0.0)
        AAParams.h = (T - AAParams.t1) / (NumberOfDates - 1.0);
    }

    const double b = CostOfCarry(r, q); // cost of carry

    AAParams.FA = ExpectedArithmeticAverage(S,
                                            b,
                                            AAParams.t1,
                                            AAParams.h,
                                            NumberOfDates);

    AAParams.EA2 = ExpectedArithmeticAverageSquared(S,
                                                    b,
                                                    sigma,
                                                    AAParams.t1,
                                                    AAParams.h,
                                                    NumberOfDates);

    // sigma_A = sqrt([Ln(E[A_T^2]) -2Ln(E[A_T])]/T)
    // NOTE: Small chance of SigmaASquared be arbitrarily small/negative
    // which would cause d1 to blow up. Hence for stability we add the max function.

    const double SigmaASquared = std::max((std::log(AAParams.EA2) - 2.0 * std::log(AAParams.FA)) / T, 0.0);

    AAParams.SigmaA = std::sqrt(SigmaASquared);

    // d1 and d2 in this has almost identical structure as BS start d1 formula, so we use the CalculateD1 helper function
    AAParams.d1 = CalculateD1(AAParams.FA, X, 0.0, 0.0, AAParams.SigmaA, T);

    AAParams.d2 = CalculateD2(AAParams.d1, AAParams.SigmaA, T);

    return AAParams;
}

// Haug discrete Asian approx - First Moment:
//
// F_A = E[A_T] = (S/n) * exp(b * t1) * [(1 - exp(b * h* n ))/(1 - e^(b*h))]
//
// Special Case when b == 0; F_A=E[A_T] = S

double AnalyticSolutionArithmeticAsian::ExpectedArithmeticAverage(double S,
                                                                  double b,
                                                                  double t1,
                                                                  double h,
                                                                  unsigned int NumberOfDates)
{
    const double n = NumberOfDates;

    // Instead odds check b == 0, due to floating point arthimetic which check if it is arbitraily small

    if (std::abs(b) <= 1e-12)
    {
        return S;
    }

    else
    {
        const double ebh = std::exp(b * h);

        return (S / n) * std::exp(b * t1) * ((1.0 - std::exp(b * h * n)) / (1.0 - ebh));
    }
}

// Haug discrete Asian approx - Second Moment:
//
// If b != 0
//
// E[(A_T)^2] = S^2 * exp((2b + sigma^2)*t1)/n^2
//                * [(1 - exp((2b + sigma^2) * h *n))/(1 - exp((2b + sigma^2) * h))
//                + (2/(1 - exp((2b + sigma^2) * h)))
//                * [(1 - exp(b * h *n))/(1 - exp(b * h)) - [(1 - exp((2b + sigma^2) * h *n))/(1 - exp((2b + sigma^2) * h))]]
//
//
// Special Case when b == 0;
//
// E[(A_T)^2] = S^2  *  exp((sigma^2)*h)/n^2
//              * [(1 - exp((sigma^2) * h *n))/(1 - exp((sigma^2) * h))
//              + exp((sigma^2)*h)/n^2
//              * [n - [(1 - exp((sigma^2) * h *n))/(1 - exp((sigma^2) * h))]]
//

double AnalyticSolutionArithmeticAsian::ExpectedArithmeticAverageSquared(double S,
                                                                         double b,
                                                                         double sigma,
                                                                         double t1,
                                                                         double h,
                                                                         unsigned int NumberOfDates)
{
    const double n = NumberOfDates;

    const double SigmaSq = sigma * sigma;

    // Instead odds check b == 0, due to floating point arthimetic which check if it is arbitraily small

    if (std::abs(b) <= 1e-12)
    {
        const double es2t1 = std::exp(SigmaSq * t1);

        const double es2h = std::exp(SigmaSq * h);

        const double OneMinusEs2h = 1.0 - es2h;

        const double Ratio = (1.0 - std::exp(SigmaSq * h * n)) / OneMinusEs2h;

        return (S * S * es2t1 / (n * n)) * (Ratio + (2.0 / OneMinusEs2h) * (n - Ratio));
    }

    else
    {

        // This was done purely to make the mathematical expression cleaner and easier to write

        const double e2bs2t1 = std::exp((2.0 * b + SigmaSq) * t1);
        const double e2bs2hn = std::exp((2.0 * b + SigmaSq) * h * n);
        const double e2bs2h = std::exp((2.0 * b + SigmaSq) * h);
        const double ebs2h = std::exp((b + SigmaSq) * h);
        const double ebhn = std::exp(b * h * n);
        const double ebh = std::exp(b * h);

        // Split equation bracket into Term 1 and Term 2 where Term2 is then split into Inner 1 and 2:

        const double Term1 = (1.0 - e2bs2hn) / (1.0 - e2bs2h);
        const double Term2Inner1 = (1.0 - ebhn) / (1.0 - ebh);
        const double Term2Inner2 = (1.0 - e2bs2hn) / (1.0 - e2bs2h);
        const double Term2 = (2.0 / (1.0 - ebs2h)) * (Term2Inner1 - Term2Inner2);

        return ((S * S * e2bs2t1) / (n * n)) * (Term1 + Term2);
    }
}