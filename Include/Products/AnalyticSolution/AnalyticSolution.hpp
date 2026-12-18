#pragma once

#include "../../Apps/ExoticOption.hpp"
#include "../../Utils/MarketData.hpp"
#include <numbers>

class AnalyticSolution
{

public:
    // default constructor and virtual destructor for polymorphism.
    AnalyticSolution() = default;
    virtual ~AnalyticSolution() = default;

    // Price using the relevant OptionType AnalyticSolution for provided inputs
    virtual double PriceOption(const ExoticOption &TheOption,
                               const MarketData &TheMarketData) const = 0;

protected:
    // Shared convenience function to extract all the underlying option info in one go
    static ExoticOption::OptionInfo GetOptionInfo(const ExoticOption &TheOption);

    // Calculate Normal CDF
    static double NormalCDF(double x);

    // Black-Schole d1 and d2 terms

    // d_1 = ( ln[S/K] + (r-q + 0.5 * sigma^2*T)/ (sigma * sqrt(T))

    static double CalculateD1(double spot,
                              double strike,
                              double interestRate,
                              double dividendYield,
                              double volatility,
                              double expiry);

    // d_2 = d_1 - sigma *sqrt(T)

    static double CalculateD2(double d1,
                              double volatility,
                              double expiry);

    // sigma*sqrt(T)

    static double VolSqrtT(double volatility, double expiry);

    // Cost of carry calculation that is used by all subclasses in Haug's book (b = r -q)

    static double CostOfCarry(double interestRate, double dividendYield);

    // Standard continuous discounting (exp(-r * T))
    static double DiscountFactor(double rate, double expiry);

    // Helpers for finder Present Value of Spot and Strike pricers

    // S * exp(-q *T)
    static double DiscountSpot(double spot,
                               double dividendYield,
                               double expiry);

    // K * exp(-r *T)
    static double DiscountStrike(double strike,
                                 double interestRate,
                                 double expiry);
};