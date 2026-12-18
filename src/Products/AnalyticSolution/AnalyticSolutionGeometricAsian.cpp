#include "../../../Include/Products/AnalyticSolution/AnalyticSolutionGeometricAsian.hpp"
#include <cmath>
#include <stdexcept>
#include <iostream>

// AnalyticSolutionGeometricAsian
//
// Implementaation using the discrte geometric-average Asian option closed-form under BLack-Scholes with
// using constant volatility and equally spaced fixing dates (based on simplified formulas of Haug's
//  and Levy's (1997) general formulas).
//

double AnalyticSolutionGeometricAsian::PriceOption(const ExoticOption &TheOption,
                                                   const MarketData &TheMarketData) const
{
    const ExoticOption::OptionInfo TheOptionInfo = GetOptionInfo(TheOption);

    // Input Validation Check
    if (TheOptionInfo.Type != ExoticOption::ProductType::GeometricAsian)
    {
        std::cerr << "AnalyticSolutionGeometricAsian: Option must be GeometricAsian." << std::endl;
        throw std::invalid_argument("AnalyticSolutionGeometricAsian: Option must be GeometricAsian.");
    }
    if (TheOptionInfo.Strike <= 0.0 || TheOptionInfo.Expiry <= 0.0 || TheOptionInfo.NumberOfDates <= 0.0 || TheMarketData.Spot <= 0 || TheMarketData.Volatility <= 0)
    {
        std::cerr << "AnalyticalSolutionGeometricArithmetic: Strike,Expiry and NumberOfDates must be > 0." << std::endl;
        throw std::invalid_argument("AnalyticalSolutionGeometricArithmetic: Strike,Expiry and NumberOfDates must be > 0.");
    }

    const double S = TheMarketData.Spot;
    const double r = TheMarketData.InterestRate;
    const double q = TheMarketData.DividendYield;
    const double sigma = TheMarketData.Volatility;
    const double T = TheOptionInfo.Expiry;
    const double X = TheOptionInfo.Strike;
    const unsigned int n = TheOptionInfo.NumberOfDates;

    const GeometricAsianParams GAParams = BuildParams(S, X, r, q, sigma, T, n);

    if (TheOptionInfo.IsCall)
    {
        return GeometricAsianCall(GAParams);
    }

    else
    {
        return GeometricAsianPut(GAParams);
    }
}

// Pricing functions (Black-Scholes adjusted forms)

double AnalyticSolutionGeometricAsian::GeometricAsianCall(const GeometricAsianParams &GAParams)
{
    return GAParams.discountSpotAdjusted * NormalCDF(GAParams.d1Adjusted) - GAParams.discountStrike * NormalCDF(GAParams.d2Adjusted);
}

// derived from Haug's book and using Put-Call parity
double AnalyticSolutionGeometricAsian::GeometricAsianPut(const GeometricAsianParams &GAParams)
{
    return GAParams.discountStrike * NormalCDF(-GAParams.d2Adjusted) - GAParams.discountSpotAdjusted * NormalCDF(-GAParams.d1Adjusted);
}

// Parameter Builder

AnalyticSolutionGeometricAsian::GeometricAsianParams
AnalyticSolutionGeometricAsian::BuildParams(double S,
                                            double X,
                                            double r,
                                            double q,
                                            double sigma,
                                            double T,
                                            unsigned int n)
{
    GeometricAsianParams GAParams;

    const double b = CostOfCarry(r, q);

    GAParams.discountStrike = DiscountStrike(X, r, T);

    // from the simplied formula (see AnalyticSolutionGeometricAsian.hpp)
    const double sigmaGSq = (sigma * sigma) * ((n + 1.0) * (2.0 * n + 1.0)) / (6.0 * n * n); //(sigma_G)^2 = sigma^2 * (n+1)(2n +1)/6n^2

    const double sigmaG = std::sqrt(sigmaGSq);

    // from the simplied formula (see AnalyticSolutionGeometricAsian.hpp)

    const double bG = b * (n + 1.0) / (2.0 * n) - (sigma * sigma) * ((n * n - 1.0) / (12.0 * n * n));

    // as discountSpot = S*exp(-q*T) we borrow functionality here setting q = -(AGParamb.gB - r)
    // to give S *exp((gB- r)*T)

    GAParams.discountSpotAdjusted = DiscountSpot(S, -(bG - r), T);

    // d1 adjusted can just use the shared helper formula CalculateD1, but for inputs we use//
    //  qEffective = r - bG and sigma = sigmaG:

    const double qEffective = r - bG;

    GAParams.d1Adjusted = CalculateD1(S, X, r, qEffective, sigmaG, T);

    GAParams.d2Adjusted = CalculateD2(GAParams.d1Adjusted, sigmaG, T);

    return GAParams;
}
