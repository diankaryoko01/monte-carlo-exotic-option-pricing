#define CATCH_CONFIG_MAIN
#include "../extern/catch2/catch.hpp"

#include "../Include/Products/AnalyticSolution/AnalyticSolutionLookback.hpp"
#include "../Include/Apps/ExoticOption.hpp"
#include "../Include/Utils/MarketData.hpp"
#include "../Include/Utils/BlackScholesAnalytical.hpp"

#include <cmath>

ExoticOption CreateLookbackAnalyticCall(double Strike, double Expiry, unsigned int NumberOfDates)
{
    return ExoticOption::CreateLookback(Strike, Expiry, NumberOfDates, true);
}

ExoticOption CreateLookbackAnalyticPut(double Strike, double Expiry, unsigned int NumberOfDates)
{
    return ExoticOption::CreateLookback(Strike, Expiry, NumberOfDates, false);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET A - Basic TheLookbackPrice Sanity Check Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// Closed-form prices should at minimum be finite real numbers and never negative

TEST_CASE("AnalyticLookback call price is non-negative and finite", "[analytic][lookback][sanity]")
{
    AnalyticSolutionLookback LookbackPricer;
    const double TheLookbackPrice = LookbackPricer.PriceOption(CreateLookbackAnalyticCall(100.0, 1.0, 12), MarketData(100.0, 0.05, 0.00, 0.20));

    REQUIRE(std::isfinite(TheLookbackPrice));
    REQUIRE(TheLookbackPrice >= 0.0);
}

TEST_CASE("AnalyticLookback put price is non-negative and finite", "[analytic][lookback][sanity]")
{
    AnalyticSolutionLookback LookbackPricer;
    const double TheLookbackPrice = LookbackPricer.PriceOption(CreateLookbackAnalyticPut(100.0, 1.0, 12), MarketData(100.0, 0.05, 0.00, 0.20));

    REQUIRE(std::isfinite(TheLookbackPrice));
    REQUIRE(TheLookbackPrice >= 0.0);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET B - Mathematical Properties Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// These tests check qualitiative properties the lookback should satisfy.
//
// Raising spot should not reduce the value of a fixed-strike lookback call.
TEST_CASE("AnalyticLookback call price increases with spot", "[analytic][lookback][properties]")
{
    AnalyticSolutionLookback LookbackPricer;
    const ExoticOption Option = CreateLookbackAnalyticCall(100.0, 1.0, 12);

    const double LowSpotPrice = LookbackPricer.PriceOption(Option, MarketData(90.0, 0.05, 0.00, 0.20));
    const double HighSpotPrice = LookbackPricer.PriceOption(Option, MarketData(110.0, 0.05, 0.00, 0.20));

    REQUIRE(HighSpotPrice >= LowSpotPrice);
}

// Raising spot should not increase the value of a fixed-strike lookback put.
TEST_CASE("AnalyticLookback put price decreases with spot", "[analytic][lookback][properties]")
{
    AnalyticSolutionLookback LookbackPricer;
    const ExoticOption Option = CreateLookbackAnalyticPut(100.0, 1.0, 12);

    const double LowSpotPrice = LookbackPricer.PriceOption(Option, MarketData(90.0, 0.05, 0.00, 0.20));
    const double HighSpotPrice = LookbackPricer.PriceOption(Option, MarketData(110.0, 0.05, 0.00, 0.20));

    REQUIRE(LowSpotPrice >= HighSpotPrice);
}

// Because the holder can benefit from the path extremum, a fixed-strike lookback call should be at least
// as valuable as the comparable vanilla European call.
TEST_CASE("AnalyticLookback call is at least as valuable as vanilla call benchmark", "[analytic][lookback][properties]")
{
    AnalyticSolutionLookback LookbackPricer;

    const double S = 100.0;
    const double K = 100.0;
    const double r = 0.05;
    const double q = 0.00;
    const double Sigma = 0.20;
    const double T = 1.0;

    const double TheLookbackCallPrice = LookbackPricer.PriceOption(CreateLookbackAnalyticCall(K, T, 12), MarketData(S, r, 0.00, Sigma));
    const double TheVanillaCallPrice = blackScholesAnalytical(S, K, r, q, Sigma, T, true);

    REQUIRE(TheLookbackCallPrice >= TheVanillaCallPrice);
}

// The same  logic should hold for the fixed-strike lookback put versus the vanilla put.
TEST_CASE("AnalyticLookback put is at least as valuable as vanilla put benchmark", "[analytic][lookback][properties]")
{
    AnalyticSolutionLookback LookbackPricer;

    const double S = 100.0;
    const double K = 100.0;
    const double r = 0.05;
    const double q = 0.00;
    const double Sigma = 0.20;
    const double T = 1.0;

    const double TheLookbackCallPrice = LookbackPricer.PriceOption(CreateLookbackAnalyticPut(K, T, 12), MarketData(S, r, 0.00, Sigma));
    const double TheVanillaCallPrice = blackScholesAnalytical(S, K, r, q, Sigma, T, false);

    REQUIRE(TheLookbackCallPrice >= TheVanillaCallPrice);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET C - Haug Output Validation Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// Comparing our result against the Haug values detailed in Table 4.8
// (we only are using the reference for the continuous fixed-strike lookback as there is no closed form discrete
// monitoring solution)
//
// Note:
// NumberOfDates  is set to 0 for  continuously monitored lookback options
// Haug's tables uses Spot = 100.0, InterestRate = 0.1 and CostOfCarry = 0.1
// (where DividendYield = InterestRate - CostOfCarry = 0.00)

const double Spot = 100.0;
const double InterestRate = 0.1;
const double DividendYield = 0.00;
const unsigned int NumberOfDates = 52;

// ITM Call, Short Maturity, low Vol.
TEST_CASE("AnalyticSolutionLookback matches Haug Table 4.8 representive continuous fixed-strike lookback call price, ITM Call, Short Maturity, low Vol.", "[analytic][lookback][validation]")
{
    AnalyticSolutionLookback LookbackPricer;
    REQUIRE(LookbackPricer.PriceOption(CreateLookbackAnalyticCall(95.0, 0.5, NumberOfDates), MarketData(Spot, InterestRate, DividendYield, 0.1)) == Approx(13.2687).margin(1e-4));
}

// ATM Call, Long Maturity, med Vol.
TEST_CASE("AnalyticSolutionLookback matches Haug Table 4.8 representive continuous fixed-strike lookback call price, ATM Call, Long Maturity, med Vol.", "[analytic][lookback][validation]")
{
    AnalyticSolutionLookback LookbackPricer;
    REQUIRE(LookbackPricer.PriceOption(CreateLookbackAnalyticCall(100.0, 1.0, NumberOfDates), MarketData(Spot, InterestRate, DividendYield, 0.2)) == Approx(21.5489).margin(1e-4));
}

// OTM Call, Long Maturity, high Vol.
TEST_CASE("AnalyticSolutionLookback matches Haug Table 4.8 representive continuous fixed-strike lookback call price, OTM Call, Long Maturity, high Vol.", "[analytic][lookback][validation]")
{
    AnalyticSolutionLookback LookbackPricer;
    REQUIRE(LookbackPricer.PriceOption(CreateLookbackAnalyticCall(105.0, 1.0, NumberOfDates), MarketData(Spot, InterestRate, DividendYield, 0.3)) == Approx(25.9002).margin(1e-4));
}

// OTM Put, Short Maturity, low Vol.
TEST_CASE("AnalyticSolutionLookback matches Haug Table 4.8 representive continuous fixed-strike lookback put price, OTM Put, Short Maturity, low Vol.", "[analytic][lookback][validation]")
{
    AnalyticSolutionLookback LookbackPricer;
    REQUIRE(LookbackPricer.PriceOption(CreateLookbackAnalyticPut(95.0, 0.5, NumberOfDates), MarketData(Spot, InterestRate, DividendYield, 0.1)) == Approx(0.6899).margin(1e-4));
}

// ATM Put, Long Maturity, med Vol.
TEST_CASE("AnalyticSolutionLookback matches Haug Table 4.8 representive continuous fixed-strike lookback put price, ATM Put, Long Maturity, med Vol.", "[analytic][lookback][validation]")
{
    AnalyticSolutionLookback LookbackPricer;
    REQUIRE(LookbackPricer.PriceOption(CreateLookbackAnalyticPut(100.0, 1.0, NumberOfDates), MarketData(Spot, InterestRate, DividendYield, 0.2)) == Approx(10.1294).margin(1e-4));
}

// ITM Put, Short Maturity, high Vol.
TEST_CASE("AnalyticSolutionLookback matches Haug Table 4.8 representive continuous fixed-strike lookback put price, ITM Put, Short Maturity, high Vol.", "[analytic][lookback][validation]")
{
    AnalyticSolutionLookback LookbackPricer;
    REQUIRE(LookbackPricer.PriceOption(CreateLookbackAnalyticPut(105.0, 0.5, NumberOfDates), MarketData(Spot, InterestRate, DividendYield, 0.3)) == Approx(17.9140).margin(1e-4));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET D - Error Handling Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// This will just check that the AnalyticSolutionLookback throws an error when an invalid argument
// in passed into PriceOption

// NumberOfDates > 0
TEST_CASE("AnalyticSolutionLookback throws for zero fixing dates", "[analytic][lookback][errors]")
{
    AnalyticSolutionLookback LookbackPricer;
    REQUIRE_THROWS_AS(LookbackPricer.PriceOption(CreateLookbackAnalyticCall(100.0, 1.0, 0), MarketData(100.0, 0.05, 0.02, 0.20)), std::invalid_argument);
}

// Spot > 0
TEST_CASE("AnalyticSolutionLookback throws for non-positive spot", "[analytic][lookback][errors]")
{
    AnalyticSolutionLookback LookbackPricer;
    REQUIRE_THROWS_AS(LookbackPricer.PriceOption(CreateLookbackAnalyticCall(100.0, 1.0, 12), MarketData(0.0, 0.05, 0.02, 0.20)), std::invalid_argument);
}

// Strike > 0
TEST_CASE("AnalyticSolutionLookback throws for non-positive strike", "[analytic][lookback][errors]")
{
    AnalyticSolutionLookback LookbackPricer;
    REQUIRE_THROWS_AS(LookbackPricer.PriceOption(CreateLookbackAnalyticCall(0.0, 1.0, 12), MarketData(100.0, 0.05, 0.02, 0.20)), std::invalid_argument);
}

// Volatility > 0
TEST_CASE("AnalyticSolutionLookback throws for non-positive volatility", "[analytic][lookback][errors]")
{
    AnalyticSolutionLookback LookbackPricer;
    REQUIRE_THROWS_AS(LookbackPricer.PriceOption(CreateLookbackAnalyticCall(100.0, 1.0, 12), MarketData(100.0, 0.05, 0.02, 0.0)), std::invalid_argument);
}

// Expiry > 0
TEST_CASE("AnalyticSolutionLookback throws for non-positive expiry", "[analytic][lookback][errors]")
{
    AnalyticSolutionLookback LookbackPricer;
    REQUIRE_THROWS_AS(LookbackPricer.PriceOption(CreateLookbackAnalyticCall(100.0, 0.0, 12), MarketData(100.0, 0.05, 0.02, 0.20)), std::invalid_argument);
}

// ExoticOption::ProductType = Lookback
TEST_CASE("AnalyticSolutionLookback throws for wrong product type", "[analytic][lookback][errors]")
{
    AnalyticSolutionLookback LookbackPricer;
    const ExoticOption TheWrongOption = ExoticOption::CreateArithmeticAsian(100.0, 1.0, 12, true);

    REQUIRE_THROWS_AS(LookbackPricer.PriceOption(TheWrongOption, MarketData(100.0, 0.05, 0.02, 0.20)), std::invalid_argument);
}
