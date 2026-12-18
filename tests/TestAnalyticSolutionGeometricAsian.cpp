#define CATCH_CONFIG_MAIN
#include "../extern/catch2/catch.hpp"

#include "../Include/Products/AnalyticSolution/AnalyticSolutionGeometricAsian.hpp"
#include "../Include/Apps/ExoticOption.hpp"
#include "../Include/Utils/MarketData.hpp"
#include "../Include/Utils/GeoAsianAnalytical.hpp"

#include <cmath>

ExoticOption CreateGeometricAsianAnalyticCall(double Strike, double Expiry, unsigned int NumberOfDates)
{
    return ExoticOption::CreateGeometricAsian(Strike, Expiry, NumberOfDates, true);
}

ExoticOption CreateGeometricAsianAnalyticPut(double Strike, double Expiry, unsigned int NumberOfDates)
{
    return ExoticOption::CreateGeometricAsian(Strike, Expiry, NumberOfDates, false);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET A - Basic TheGAPrice Sanity Check Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// Closed-form prices should at minimum be finite real numbers and never negative

TEST_CASE("AnalyticSolutionGeometricAsian call price is non-negative and finite", "[analytic][geometric][sanity]")
{
    AnalyticSolutionGeometricAsian GAPricer;
    const ExoticOption TheOption = CreateGeometricAsianAnalyticCall(100.0, 1.0, 12);
    const MarketData TheMarketData(100.0, 0.05, 0.02, 0.20);

    const double TheGAPrice = GAPricer.PriceOption(TheOption, TheMarketData);

    REQUIRE(std::isfinite(TheGAPrice));
    REQUIRE(TheGAPrice >= 0.0);
}

TEST_CASE("AnalyticSolutionGeometricAsian put price is non-negative and finite", "[analytic][geometric][sanity]")
{
    AnalyticSolutionGeometricAsian GAPricer;
    const ExoticOption TheOption = CreateGeometricAsianAnalyticPut(100.0, 1.0, 12);
    const MarketData TheMarketData(100.0, 0.05, 0.02, 0.20);

    const double TheGAPrice = GAPricer.PriceOption(TheOption, TheMarketData);

    REQUIRE(std::isfinite(TheGAPrice));
    REQUIRE(TheGAPrice >= 0.0);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET B - Mathematical Properties Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// Tests the monotonicity properties that the closed-form solution should exhibit

// Increasing spot should not reduce the value of a call option.
TEST_CASE("AnalyticSolutionGeometricAsian call price increases with spot", "[analytic][geometric][properties]")
{
    AnalyticSolutionGeometricAsian GAPricer;
    const ExoticOption TheOption = CreateGeometricAsianAnalyticCall(100.0, 1.0, 12);

    const double LowSpotPrice = GAPricer.PriceOption(TheOption, MarketData(90.0, 0.05, 0.02, 0.20));
    const double HighSpotPrice = GAPricer.PriceOption(TheOption, MarketData(110.0, 0.05, 0.02, 0.20));

    REQUIRE(HighSpotPrice >= LowSpotPrice);
}

// Increasing the spot should not increase the value of a put
TEST_CASE("AnalyticSolutionGeometricAsian call price should decrease with spot", "[analytic][geometric][properties]")
{
    AnalyticSolutionGeometricAsian GAPricer;
    const ExoticOption TheOption = CreateGeometricAsianAnalyticPut(100.0, 1.0, 12);

    const double LowSpotPrice = GAPricer.PriceOption(TheOption, MarketData(90.0, 0.05, 0.02, 0.20));
    const double HighSpotPrice = GAPricer.PriceOption(TheOption, MarketData(110.0, 0.05, 0.02, 0.20));

    REQUIRE(HighSpotPrice <= LowSpotPrice);
}

// Raising strike should not increase the value of a call.
TEST_CASE("AnalyticSolutionGeometricAsian call price decreases with strike", "[analytic][geometric][properties]")
{
    AnalyticSolutionGeometricAsian GAPricer;
    const MarketData TheMarketData(100.0, 0.05, 0.02, 0.20);

    const double LowStrikePrice = GAPricer.PriceOption(CreateGeometricAsianAnalyticCall(90.0, 1.0, 12), TheMarketData);
    const double HighStrikePrice = GAPricer.PriceOption(CreateGeometricAsianAnalyticCall(110.0, 1.0, 12), TheMarketData);

    REQUIRE(LowStrikePrice >= HighStrikePrice);
}

// Raising strike should not decrease the value of a put.
TEST_CASE("AnalyticSolutionGeometricAsian put price increases with strike", "[analytic][geometric][properties]")
{
    AnalyticSolutionGeometricAsian GAPricer;
    const MarketData TheMarketData(100.0, 0.05, 0.02, 0.20);

    const double LowStrikePrice = GAPricer.PriceOption(CreateGeometricAsianAnalyticPut(90.0, 1.0, 12), TheMarketData);
    const double HighStrikePrice = GAPricer.PriceOption(CreateGeometricAsianAnalyticPut(110.0, 1.0, 12), TheMarketData);

    REQUIRE(HighStrikePrice >= LowStrikePrice);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET C - Haug Approx. Validation against Continuous Value  Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// No Direct comparison for a Haug ouput table, but we can use the continuous time put Geometric Average option example (p. 183) as an
// approximate benchmark. The test checks ether the resulting discrete price is within 0.5 margin of the continuous solution

TEST_CASE("AnalyticSolutionGeometricAsian matches Haug's geometric average put option example", "[analytic][geometric][validation]")
{
    AnalyticSolutionGeometricAsian GAPricer;

    REQUIRE(GAPricer.PriceOption(CreateGeometricAsianAnalyticPut(85.0, 0.25, 92), MarketData(80.0, 0.05, 0.03, 0.20)) == Approx(4.6922).margin(0.5));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET D - Error Handling Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// This will just check that the AnalyticSolutionGeometricAsian throws an error when an invalid argument
// in passed into PriceOption

// NumberOfDates > 0
TEST_CASE("AnalyticSolutionGeometricAsian throws for zero fixing dates", "[analytic][geometric][errors]")
{
    AnalyticSolutionGeometricAsian GAPricer;
    REQUIRE_THROWS_AS(GAPricer.PriceOption(CreateGeometricAsianAnalyticCall(100.0, 1.0, 0), MarketData(100.0, 0.05, 0.02, 0.20)), std::invalid_argument);
}

// Spot > 0
TEST_CASE("AnalyticSolutionGeometricAsian throws for non-positive spot", "[analytic][geometric][errors]")
{
    AnalyticSolutionGeometricAsian GAPricer;
    REQUIRE_THROWS_AS(GAPricer.PriceOption(CreateGeometricAsianAnalyticCall(100.0, 1.0, 12), MarketData(0.0, 0.05, 0.02, 0.20)), std::invalid_argument);
}

// Strike > 0
TEST_CASE("AnalyticSolutionGeometricAsian throws for non-positive strike", "[analytic][geometric][errors]")
{
    AnalyticSolutionGeometricAsian GAPricer;
    REQUIRE_THROWS_AS(GAPricer.PriceOption(CreateGeometricAsianAnalyticCall(0.0, 1.0, 12), MarketData(100.0, 0.05, 0.02, 0.20)), std::invalid_argument);
}

// Volatility > 0
TEST_CASE("AnalyticSolutionGeometricAsian throws for non-positive volatility", "[analytic][geometric][errors]")
{
    AnalyticSolutionGeometricAsian GAPricer;
    REQUIRE_THROWS_AS(GAPricer.PriceOption(CreateGeometricAsianAnalyticCall(100.0, 1.0, 12), MarketData(100.0, 0.05, 0.02, 0.0)), std::invalid_argument);
}

// Expiry > 0
TEST_CASE("AnalyticSolutionGeometricAsian throws for non-positive expiry", "[analytic][geometric][errors]")
{
    AnalyticSolutionGeometricAsian GAPricer;
    REQUIRE_THROWS_AS(GAPricer.PriceOption(CreateGeometricAsianAnalyticCall(100.0, 0.0, 12), MarketData(100.0, 0.05, 0.02, 0.20)), std::invalid_argument);
}

// ExoticOption::ProductType = GeometricAsian
TEST_CASE("AnalyticSolutionGeometricAsian throws for wrong product type", "[analytic][geometric][errors]")
{
    AnalyticSolutionGeometricAsian GAPricer;
    const ExoticOption TheWrongOption = ExoticOption::CreateArithmeticAsian(100.0, 1.0, 12, true);

    REQUIRE_THROWS_AS(GAPricer.PriceOption(TheWrongOption, MarketData(100.0, 0.05, 0.02, 0.20)), std::invalid_argument);
}