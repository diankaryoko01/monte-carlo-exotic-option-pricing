#include "../../../Include/Products/AnalyticSolution/AnalyticSolutionLookback.hpp"
#include <cmath>
#include <stdexcept>
#include <iostream>

// AnalyticSolutionLookback
//
// Based on the ExoticOption PathDependentLookback input, the function will decide on the type of options
//
//  IsCall = true --> ThePayOff(Smax) = max(Smax - X, 0) fixed-strike call
//  IsCall = false --? ThePayOff(Smin) = max(X - Smin, 0) fixed-strike put
//
// As technically pricing a newly issued Lookback, the running max/min = Spot at inception

double AnalyticSolutionLookback::PriceOption(const ExoticOption &TheOption,
                                             const MarketData &TheMarketData) const
{
    const ExoticOption::OptionInfo TheOptionInfo = GetOptionInfo(TheOption);

    // Input Validation Check
    if (TheOptionInfo.Type != ExoticOption::ProductType::Lookback)
    {
        std::cerr << "AnalyticSolutionLookback: Option must be Lookback." << std::endl;
        throw std::invalid_argument("AnalyticSolutionLookback: Option must be Lookback.");
    }
    if (TheOptionInfo.Strike <= 0.0 || TheOptionInfo.Expiry <= 0.0 || TheOptionInfo.NumberOfDates <= 0.0 || TheMarketData.Spot <= 0.0 || TheMarketData.Volatility <= 0.0)
    {
        std::cerr << "AnalyticalSolutionLookback: Strike,Expiry and NumberOfDates must be > 0." << std::endl;
        throw std::invalid_argument("AnalyticalSolutionGeometricLookback: Strike,Expiry and NumberOfDates must be > 0.");
    }

    const double S = TheMarketData.Spot;
    const double r = TheMarketData.InterestRate;
    const double q = TheMarketData.DividendYield;
    const double sigma = TheMarketData.Volatility;
    const double T = TheOptionInfo.Expiry;
    const double X = TheOptionInfo.Strike;

    const double SExtreme = S;

    const LookbackParams LBParams = BuildParams(S, X, SExtreme, r, q, sigma, T);

    if (TheOptionInfo.IsCall)
    {
        return FixStrikeLookbackCall(LBParams);
    }

    else
    {
        return FixStrikeLookbackPut(LBParams);
    }
}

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
//
//
// NOTE: The formula expression contains 1/b, but the bracket as the bracket vanishes  as b --> 0,
// the true behaviour is a finite limit rather than letting the term blow up.
// so returns a value 0.0 for small abs(b) as a numerical approx. rather than a generally limiting value

double AnalyticSolutionLookback::ReflectionTerm(const LookbackParams &LBParams,
                                                double densityWeight,
                                                double reflectedProb,
                                                double carryProb)
{

    if (abs(LBParams.b) <= 1e-10)
    {
        return 0.0;
    }

    const double discountSpotAtR = LBParams.S * DiscountFactor(LBParams.r, LBParams.T);

    return discountSpotAtR * (LBParams.sigma * LBParams.sigma / (2.0 * LBParams.b)) *
           (-densityWeight * NormalCDF(reflectedProb) + LBParams.ebT * NormalCDF(carryProb));
}

// Fixed-Strike Lookback Call Haug. 4.15.2, eq. (4.43)

double AnalyticSolutionLookback::FixStrikeLookbackCall(const LookbackParams &LBParams)
{
    const double Smax = LBParams.SExtreme;

    const double shift = (2.0 * LBParams.b / LBParams.sigma) * std::sqrt(LBParams.T);

    const double discountSmax = Smax * DiscountFactor(LBParams.r, LBParams.T);

    // Standard Case: X >= S_max

    if (LBParams.X >= Smax)
    {
        return LBParams.discountSpot * NormalCDF(LBParams.d1) - LBParams.discountStrike * NormalCDF(LBParams.d2) + ReflectionTerm(LBParams, LBParams.RatioFixPower, LBParams.d1 - shift, LBParams.d1);
    }
    // Breached Strike Case:  X < Smax

    else
    {
        return (discountSmax - LBParams.discountStrike) + LBParams.discountSpot * NormalCDF(LBParams.eORf1) - discountSmax * NormalCDF(LBParams.eORf2) + ReflectionTerm(LBParams, LBParams.RatioExtremePower, LBParams.eORf1 - shift, LBParams.eORf1);
    }
}

// Fixed-Strike Lookback Put Haug. 4.15.2, eq. (4.44)

double AnalyticSolutionLookback::FixStrikeLookbackPut(const LookbackParams &LBParams)
{
    const double Smin = LBParams.SExtreme;

    const double shift = (2.0 * LBParams.b / LBParams.sigma) * std::sqrt(LBParams.T);

    const double discountSmin = Smin * DiscountFactor(LBParams.r, LBParams.T);

    // Standard Case: X <= S_min

    if (LBParams.X <= Smin)
    {
        return LBParams.discountStrike * NormalCDF(-LBParams.d2) - LBParams.discountSpot * NormalCDF(-LBParams.d1) - ReflectionTerm(LBParams, LBParams.RatioFixPower, -LBParams.d1 + shift, -LBParams.d1);
    }
    // Breached Strike Case:  X > Smin

    else
    {
        return (LBParams.discountStrike - discountSmin) - LBParams.discountSpot * NormalCDF(-LBParams.eORf1) + discountSmin * NormalCDF(-LBParams.eORf2) - ReflectionTerm(LBParams, LBParams.RatioExtremePower, -LBParams.eORf1 + shift, -LBParams.eORf1);
    }
}

AnalyticSolutionLookback::LookbackParams AnalyticSolutionLookback::BuildParams(double S,
                                                                               double X,
                                                                               double SExtreme,
                                                                               double r,
                                                                               double q,
                                                                               double sigma,
                                                                               double T)

{
    LookbackParams LBParams;

    LBParams.S = S;
    LBParams.SExtreme = SExtreme;
    LBParams.X = X;
    LBParams.r = r;
    LBParams.b = CostOfCarry(r, q); // cost of carry
    LBParams.sigma = sigma;
    LBParams.T = T;

    LBParams.svt = VolSqrtT(sigma, T);
    LBParams.discountSpot = DiscountSpot(S, q, T);     // S*exp((b-r) * T) = S*exp(-q * T)
    LBParams.discountStrike = DiscountStrike(X, r, T); // X*exp(-r * T)
    LBParams.ebT = std::exp(LBParams.b * T);

    // Standard Case argument realtive to the fixed strike X

    LBParams.d1 = CalculateD1(S, X, r, q, sigma, T);
    LBParams.d2 = CalculateD2(LBParams.d1, sigma, T);

    // As b = r - q, need to check if b is arb. small due to floating point arthimetic verus
    // checking if b == 0

    LBParams.RatioFixPower = (std::abs(LBParams.b) > 1e-10) ? std::pow(S / X, -2.0 * LBParams.b / (sigma * sigma)) : 1.0;

    // Breached-strike Case arguments relative to the running extremeValue, SExtreme

    // Note - both eORf1 and EORf2 are algebraically identical to the calculation for d1 and d2
    // expect X = Smin or Smax
    LBParams.eORf1 = CalculateD1(S, SExtreme, r, q, sigma, T);
    LBParams.eORf2 = CalculateD2(LBParams.eORf1, sigma, T);

    // As b = r - q, need to check if b is arb. small due to floating point arthimetic verus
    // checking if b == 0

    LBParams.RatioExtremePower = (std::abs(LBParams.b) > 1e-10) ? std::pow(S / SExtreme, -2.0 * LBParams.b / (sigma * sigma)) : 1.0;

    return LBParams;
}
