#define CATCH_CONFIG_MAIN
#include "../extern/catch2/catch.hpp"

#include "../Include/Products/AnalyticSolution/AnalyticSolutionArithmeticAsian.hpp"
#include "../Include/Apps/ExoticOption.hpp"
#include "../Include/Utils/MarketData.hpp"
#include "../Include/Products/AnalyticSolution/AnalyticSolutionGeometricAsian.hpp"

#include <cmath>
#include <stdexcept>

ExoticOption CreateArithmeticAsianAnalyticCall(double Strike, double Expiry, unsigned int NumberOfDates)
{
    return ExoticOption::CreateArithmeticAsian(Strike, Expiry, NumberOfDates, true);
}

ExoticOption CreateArithmeticAsianAnalyticPut(double Strike, double Expiry, unsigned int NumberOfDates)
{
    return ExoticOption::CreateArithmeticAsian(Strike, Expiry, NumberOfDates, false);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET A - Basic Price Sanity Check Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// Closed-form prices should at minimum be finite real numbers and never negative

TEST_CASE("AnalyticSolutionArithmeticAsian call price is non-negative and finite", "[analytic][arithmetic][sanity]")
{
    AnalyticSolutionArithmeticAsian AAPricer;
    const ExoticOption TheOption = CreateArithmeticAsianAnalyticCall(100.0, 1.0, 12);
    const MarketData TheMarketData(100.0, 0.05, 0.02, 0.20);

    const double TheAAPrice = AAPricer.PriceOption(TheOption, TheMarketData);

    REQUIRE(std::isfinite(TheAAPrice));
    REQUIRE(TheAAPrice >= 0.0);
}

TEST_CASE("AnalyticSolutionArithmeticAsian put price is non-negative and finite", "[analytic][arithmetic][sanity]")
{
    AnalyticSolutionArithmeticAsian AAPricer;
    const ExoticOption TheOption = CreateArithmeticAsianAnalyticPut(100.0, 1.0, 12);
    const MarketData TheMarketData(100.0, 0.05, 0.02, 0.20);

    const double TheAAPrice = AAPricer.PriceOption(TheOption, TheMarketData);

    REQUIRE(std::isfinite(TheAAPrice));
    REQUIRE(TheAAPrice >= 0.0);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET B - Mathematical Properties Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////

// Call monotonocity with spot price
TEST_CASE("AnalyticSolutionArithmeticAsian call price should increases with spot", "[analytic][arithmetic][properties]")
{
    AnalyticSolutionArithmeticAsian AAPricer;
    const ExoticOption TheOption = CreateArithmeticAsianAnalyticCall(100.0, 1.0, 12);

    const double LowSpotPrice = AAPricer.PriceOption(TheOption, MarketData(90.0, 0.05, 0.02, 0.20));
    const double HighSpotPrice = AAPricer.PriceOption(TheOption, MarketData(110.0, 0.05, 0.02, 0.20));

    REQUIRE(HighSpotPrice >= LowSpotPrice);
}

// Put monotonocity with spot price
TEST_CASE("AnalyticSolutionArithmeticAsian put price should decrease iwth spot", "[analytic][arithmetic][properties]")
{
    AnalyticSolutionArithmeticAsian AAPricer;
    const ExoticOption TheOption = CreateArithmeticAsianAnalyticPut(100.0, 1.0, 12);

    const double LowSpotPrice = AAPricer.PriceOption(TheOption, MarketData(90.0, 0.05, 0.02, 0.20));
    const double HighSpotPrice = AAPricer.PriceOption(TheOption, MarketData(110.0, 0.05, 0.02, 0.20));

    REQUIRE(HighSpotPrice <= LowSpotPrice);
}

// Call monotonocity with strike
TEST_CASE("AnalyticSolutionArithmeticAsian call price should ecreases with strike", "[analytic][arithmetic][properties]")
{
    AnalyticSolutionArithmeticAsian AAPricer;
    const MarketData TheMarketData(100.0, 0.05, 0.02, 0.20);

    const double LowStrikePrice = AAPricer.PriceOption(CreateArithmeticAsianAnalyticCall(90.0, 1.0, 12), TheMarketData);
    const double HighStrikePrice = AAPricer.PriceOption(CreateArithmeticAsianAnalyticCall(110.0, 1.0, 12), TheMarketData);

    REQUIRE(LowStrikePrice >= HighStrikePrice);
}

// Put monotonocity with strike
TEST_CASE("AnalyticSolutionArithmeticAsian put price should increases with strike", "[analytic][arithmetic][properties]")
{
    AnalyticSolutionArithmeticAsian AAPricer;
    const MarketData TheMarketData(100.0, 0.05, 0.02, 0.20);

    const double LowStrikePrice = AAPricer.PriceOption(CreateArithmeticAsianAnalyticPut(90.0, 1.0, 12), TheMarketData);
    const double HighStrikePrice = AAPricer.PriceOption(CreateArithmeticAsianAnalyticPut(110.0, 1.0, 12), TheMarketData);

    REQUIRE(HighStrikePrice >= LowStrikePrice);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET C - Haug Output Validation Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// Comparing our result against the Haug values detailed in Table 4.26 - discrete arithmetic average call options approx.)
//
// Note:
// Haug's tables uses, NumberOfDates = 27, Spot = 100.0, Expiry = 0.5, InterestRate = 0.08 and CostOfCarry = 0.03
// (where DividendYield = InterestRate - CostOfCarry = 0.05)

const double Strike = 100.0;
const double Expiry = 0.5;
const double InterestRate = 0.08;
const double DividendYield = 0.05;
const unsigned int NumberOfDates = 27;

// OTM: Spot < Strike, low vol.
TEST_CASE("AnalyticSolutionArthimeticAsian matches Haug Table 4.26 arthimetic asian call prices, Spot = 95, Vol. = 0.10", "[analytic][arthimetic][validation]")
{
    AnalyticSolutionArithmeticAsian AAPricer;

    REQUIRE(AAPricer.PriceOption(CreateArithmeticAsianAnalyticCall(Strike, Expiry, NumberOfDates), MarketData(95.0, InterestRate, DividendYield, 0.10)) == Approx(0.2719).margin(1e-4));
}

// ATM: Spot = Strike, med. vol.
TEST_CASE("AnalyticSolutionArthimeticAsian matches Haug Table 4.26 arthimetic asian call prices, Spot = 100, vol. = 0.20", "[analytic][arthimetic][validation]")
{
    AnalyticSolutionArithmeticAsian AAPricer;

    REQUIRE(AAPricer.PriceOption(CreateArithmeticAsianAnalyticCall(Strike, Expiry, NumberOfDates), MarketData(100.0, InterestRate, DividendYield, 0.20)) == Approx(3.4961).margin(1e-4));
}

// ITM: Spot > Strike, high. vol.
TEST_CASE("AnalyticSolutionArthimeticAsian matches Haug Table 4.26 arthimetic asian call prices, Spot = 105, vol. = 0.30", "[analytic][arthimetic][validation]")
{
    AnalyticSolutionArithmeticAsian AAPricer;

    REQUIRE(AAPricer.PriceOption(CreateArithmeticAsianAnalyticCall(Strike, Expiry, NumberOfDates), MarketData(105.0, InterestRate, DividendYield, 0.30)) == Approx(8.0874).margin(1e-4));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET D - Error Handling Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// This will just check that the AnalyticSolutionArithmeticAsian throws an error when an invalid argument
// in passed into PriceOption

// NumberOfDates > 0
TEST_CASE("AnalyticSolutionArithmeticAsian throws for zero fixing dates", "[analytic][arithmetic][errors]")
{
    AnalyticSolutionArithmeticAsian AAPricer;
    REQUIRE_THROWS_AS(AAPricer.PriceOption(CreateArithmeticAsianAnalyticCall(100.0, 1.0, 0), MarketData(100.0, 0.05, 0.02, 0.20)), std::invalid_argument);
}

// Spot > 0
TEST_CASE("AnalyticSolutionArithmeticAsian throws for non-positive spot", "[analytic][arithmetic][errors]")
{
    AnalyticSolutionArithmeticAsian AAPricer;
    REQUIRE_THROWS_AS(AAPricer.PriceOption(CreateArithmeticAsianAnalyticCall(100.0, 1.0, 12), MarketData(0.0, 0.05, 0.02, 0.20)), std::invalid_argument);
}

// Strike > 0
TEST_CASE("AnalyticSolutionArithmeticAsian throws for non-positive strike", "[analytic][arithmetic][errors]")
{
    AnalyticSolutionArithmeticAsian AAPricer;
    REQUIRE_THROWS_AS(AAPricer.PriceOption(CreateArithmeticAsianAnalyticCall(0.0, 1.0, 12), MarketData(100.0, 0.05, 0.02, 0.20)), std::invalid_argument);
}

// Volatility > 0
TEST_CASE("AnalyticSolutionArithmeticAsian throws for non-positive volatility", "[analytic][arithmetic][errors]")
{
    AnalyticSolutionArithmeticAsian AAPricer;
    REQUIRE_THROWS_AS(AAPricer.PriceOption(CreateArithmeticAsianAnalyticCall(100.0, 1.0, 12), MarketData(100.0, 0.05, 0.02, 0.0)), std::invalid_argument);
}

// Expiry > 0
TEST_CASE("AnalyticSolutionArithmeticAsian throws for non-positive expiry", "[analytic][arithmetic][errors]")
{
    AnalyticSolutionArithmeticAsian AAPricer;
    REQUIRE_THROWS_AS(AAPricer.PriceOption(CreateArithmeticAsianAnalyticCall(100.0, 0.0, 12), MarketData(100.0, 0.05, 0.02, 0.20)), std::invalid_argument);
}

// ExoticOption::ProductType = ArthimeticAsian
TEST_CASE("AnalyticSolutionArithmeticAsian throws for wrong product type", "[analytic][arithmetic][errors]")
{
    AnalyticSolutionArithmeticAsian AAPricer;
    const ExoticOption TheWrongOption = ExoticOption::CreateGeometricAsian(100.0, 1.0, 12, true);

    REQUIRE_THROWS_AS(AAPricer.PriceOption(TheWrongOption, MarketData(100.0, 0.05, 0.02, 0.20)), std::invalid_argument);
}