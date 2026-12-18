#include "../../../Include/Products/AnalyticSolution/AnalyticSolution.hpp"
#include <cmath>
#include <numbers>

// Getting Option specific data from the ExoticOption TheOption
ExoticOption::OptionInfo AnalyticSolution::GetOptionInfo(const ExoticOption &TheOption)
{
    return TheOption.GetOptionInfo();
}

// Normal CDF and PDF formulas
double AnalyticSolution::NormalCDF(double x)
{
    return 0.5 * std::erfc(-x / std::sqrt(2.0));
}

// Black-Scholes vanilla option pricer  helper functions: d_1, d_2 and sigma *sqrt(T)

double AnalyticSolution::CalculateD1(double spot,
                                     double strike,
                                     double interestRate,
                                     double dividendYield,
                                     double volatility,
                                     double expiry)
{
    return (std::log(spot / strike) + (interestRate - dividendYield +
                                       0.5 * volatility * volatility) *
                                          expiry) /
           (volatility * std::sqrt(expiry));
}

double AnalyticSolution::CalculateD2(double d1,
                                     double volatility,
                                     double expiry)
{

    return d1 - volatility * std::sqrt(expiry);
}

double AnalyticSolution::VolSqrtT(double volatility, double expiry)
{
    return volatility * std::sqrt(expiry);
}

// Cost of carry calculation that is used by all subclasses in Haug's book (b = r -q)

double AnalyticSolution::CostOfCarry(double interestRate, double dividendYield)
{
    return interestRate - dividendYield;
}

// Discounting factor formulas and forward price calculator

double AnalyticSolution::DiscountFactor(double rate, double expiry)
{
    return std::exp(-rate * expiry);
}

double AnalyticSolution::DiscountSpot(double spot,
                                      double dividendYield,
                                      double expiry)
{
    return spot * std::exp(-dividendYield * expiry);
}

double AnalyticSolution::DiscountStrike(double strike,
                                        double interestRate,
                                        double expiry)
{
    return strike * std::exp(-interestRate * expiry);
}