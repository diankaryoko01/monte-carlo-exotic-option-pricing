#define CATCH_CONFIG_MAIN
#include "../extern/catch2/catch.hpp"

#include "../Include/Products/AnalyticSolution/AnalyticSolutionBarrier.hpp"
#include "../Include/Apps/ExoticOption.hpp"
#include "../Include/Utils/MarketData.hpp"
#include "../Include/Utils/BlackScholesAnalytical.hpp"

#include <cmath>
#include <stdexcept>

// Helper functions

ExoticOption CreateBarrierAnalyticCall(double Strike, double Expiry, unsigned int NumberOfDates, double Barrier, double Rebate)
{
    return ExoticOption::CreateBarrier(Strike, Expiry, NumberOfDates, true, Barrier, Rebate);
}

ExoticOption CreateBarrierAnalyticPut(double Strike, double Expiry, unsigned int NumberOfDates, double Barrier, double Rebate)
{
    return ExoticOption::CreateBarrier(Strike, Expiry, NumberOfDates, false, Barrier, Rebate);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET A - Basic Price Sanity Check Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// Closed-form prices should at minimum be finite real numbers and never negative

TEST_CASE("AnalyticSolutionBarrier call price is non-negative and finite", "[analytic[barrier][sanity]")
{
    AnalyticSolutionBarrier BarrierPricer;
    const ExoticOption TheOption = CreateBarrierAnalyticCall(100.0, 1.0, 12, 80.0, 0);
    const double TheBarrierPrice = BarrierPricer.PriceOption(TheOption, MarketData(100.0, 0.05, 0.00, 0.20));

    REQUIRE(std::isfinite(TheBarrierPrice));
    REQUIRE(TheBarrierPrice >= 0.0);
}

TEST_CASE("AnalyticSolutionBarrier put price is non-negative and finite", "[analytic[barrier][sanity]")
{
    AnalyticSolutionBarrier BarrierPricer;
    const ExoticOption TheOption = CreateBarrierAnalyticPut(100.0, 1.0, 12, 80.0, 0);
    const double TheBarrierPrice = BarrierPricer.PriceOption(TheOption, MarketData(100.0, 0.05, 0.00, 0.20));

    REQUIRE(std::isfinite(TheBarrierPrice));
    REQUIRE(TheBarrierPrice >= 0.0);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET B - Mathematical Properties Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// These tests check qualitiative properties the barrier should satisfy.

// A higher rebate can only add value to a knock-out barrier option, it should never reduce it's value

TEST_CASE("AnalyticSolutionBarrier price increases with rebate", "[analytic][barrier][properties]")
{
    AnalyticSolutionBarrier BarrierPricer;

    const MarketData TheMarketData(100.0, 0.05, 0.00, 0.20);

    const double NoRebate = BarrierPricer.PriceOption(CreateBarrierAnalyticCall(100.0, 1.0, 12, 80.0, 0.0), TheMarketData);
    const double IncludeRebate = BarrierPricer.PriceOption(CreateBarrierAnalyticCall(100.0, 1.0, 12, 80.0, 5.0), TheMarketData);

    REQUIRE(IncludeRebate >= NoRebate);
}

// A down-and-out call removes paths that a vanilla option would keep, so it should not exceeed the value
// of a compariable Black-Scholes Call option

TEST_CASE("ANalyticBarrier down-and-out call is no more valuable than comparable BS vanilla call", "[analytic][barrier][properties]")
{
    AnalyticSolutionBarrier BarrierPricer;

    const double Spot = 100.0;
    const double Strike = 100.0;
    const double InterestRate = 0.05;
    const double DividendYield = 0.02;
    const double Volatility = 0.20;
    const double Expiry = 1.0;

    MarketData TheMarketData(Spot, InterestRate, DividendYield, Volatility);

    const double TheBarrierCallOptionPrice = BarrierPricer.PriceOption(CreateBarrierAnalyticCall(100.0, 1.0, 12, 80.0, 0.0), TheMarketData);
    const double TheVanillaCallOptionPrice = blackScholesAnalytical(Spot, Strike, InterestRate, DividendYield, Volatility, Expiry, true);

    REQUIRE(TheBarrierCallOptionPrice <= TheVanillaCallOptionPrice);
}

// For a down-and-out call away from the barrier, raising the spot should not reduce its value

TEST_CASE("AnalyticSolutionBarrier call price increases with spot away from barrier", "[analytic][barrier][properties]")
{
    AnalyticSolutionBarrier BarrierPricer;

    const ExoticOption TheOption = CreateBarrierAnalyticCall(100.0, 1.0, 12, 80.0, 0.0);

    const double LowSpotPrice = BarrierPricer.PriceOption(TheOption, MarketData(90.0, 0.05, 0.02, 0.20));
    const double HighSpotPrice = BarrierPricer.PriceOption(TheOption, MarketData(110.0, 0.05, 0.02, 0.20));

    REQUIRE(HighSpotPrice >= LowSpotPrice);
}

// For a down-and-out put away from the barrier, raising the spot should not reduce its value

TEST_CASE("AnalyticSolutionBarrier put price falls with spot away from barrier", "[analytic][barrier][properties]")
{
    AnalyticSolutionBarrier BarrierPricer;

    const ExoticOption TheOption = CreateBarrierAnalyticPut(100.0, 1.0, 12, 80.0, 0.0);

    const double LowSpotPrice = BarrierPricer.PriceOption(TheOption, MarketData(90.0, 0.05, 0.02, 0.20));
    const double HighSpotPrice = BarrierPricer.PriceOption(TheOption, MarketData(110.0, 0.05, 0.02, 0.20));

    REQUIRE(HighSpotPrice <= LowSpotPrice);
}

// The implementation includes a discrete-monitoring correction, so turning on monitoring dates
// should in general change the price relative to the continuous-monitoring style input

TEST_CASE("AnalyticSolutionBarrier discrte monitoring correct changes price when NumberOfDates is positive", "[analytic][barrier][properties]")
{

    AnalyticSolutionBarrier BarrierPricer;

    const MarketData TheMarketData(100.0, 0.05, 0.00, 0.20);

    const double ContinousBarrierOptionPrice = BarrierPricer.PriceOption(CreateBarrierAnalyticCall(100.0, 1.0, 0, 80.0, 0), TheMarketData);
    const double DiscreteBarrierOptionPrice = BarrierPricer.PriceOption(CreateBarrierAnalyticCall(100.0, 1.0, 12, 80.0, 0), TheMarketData);

    REQUIRE(DiscreteBarrierOptionPrice != ContinousBarrierOptionPrice);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET C - Haug Output Validation Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// Comparing our result against the Haug values detailed in Table 4.13
// (we only have reference details for standard  down-and-out barrier options with continuous monitoring)
//
// Note:
// NumberOfDates  is set to 0 for  continuously monitored barrier options
// Haug's tables uses Spot = 100.0 , Rebate = 3.0, Expiry = 0.5, InterestRate = 0.08 and CostOfCarry = 0.04
// (where DividendYield = InterestRate - CostOfCarry = 0.04)

const double Spot = 100.0;
const double Expiry = 0.5;
const double Rebate = 3.0;
const double InterestRate = 0.08;
const double DividendYield = 0.04;
const unsigned int NumberOfDates = 0;

// Call, Strike < Barrier
TEST_CASE("AnalyticSolutionBarrier matches Haug Table 4.13 representive down-and-out call prices, Strike = 90, Barrier = 95, Vol. = 0.25 and 0.3  ", "[analytic][barrier][validation]")
{
    AnalyticSolutionBarrier BarrierPricer;
    REQUIRE(BarrierPricer.PriceOption(CreateBarrierAnalyticCall(90.0, Expiry, NumberOfDates, 95.0, Rebate), MarketData(Spot, InterestRate, DividendYield, 0.25)) == Approx(9.0246).margin(1e-4));
    REQUIRE(BarrierPricer.PriceOption(CreateBarrierAnalyticCall(90.0, Expiry, NumberOfDates, 95.0, Rebate), MarketData(Spot, InterestRate, DividendYield, 0.3)) == Approx(8.8334).margin(1e-4));
}

// Call, Strike >= Barrier
TEST_CASE("AnalyticSolutionBarrier matches Haug Table 4.13 representive down-and-out call prices, Strike = 100, Barrier = 95, Vol. 0.25 and 0.3 ", "[analytic][barrier][validation]")
{
    AnalyticSolutionBarrier BarrierPricer;
    REQUIRE(BarrierPricer.PriceOption(CreateBarrierAnalyticCall(100.0, Expiry, NumberOfDates, 95.0, Rebate), MarketData(Spot, InterestRate, DividendYield, 0.25)) == Approx(6.7924).margin(1e-4));
    REQUIRE(BarrierPricer.PriceOption(CreateBarrierAnalyticCall(100.0, Expiry, NumberOfDates, 95.0, Rebate), MarketData(Spot, InterestRate, DividendYield, 0.3)) == Approx(7.0285).margin(1e-4));
}

// Call, Strike << Barrier, value should reduce to rebate
TEST_CASE("AnalyticSolutionBarrier matches Haug Table 4.13 representive down-and-out call prices, Strike = 90, Barrier = 100, Vol. 0.25 and 0.3 ", "[analytic][barrier][validation]")
{
    AnalyticSolutionBarrier BarrierPricer;
    REQUIRE(BarrierPricer.PriceOption(CreateBarrierAnalyticCall(90.0, Expiry, NumberOfDates, 100.0, Rebate), MarketData(Spot, InterestRate, DividendYield, 0.25)) == Approx(3.000).margin(1e-4));
    REQUIRE(BarrierPricer.PriceOption(CreateBarrierAnalyticCall(90.0, Expiry, NumberOfDates, 100.0, Rebate), MarketData(Spot, InterestRate, DividendYield, 0.3)) == Approx(3.000).margin(1e-4));
}

// Put, Strike < Barrier
TEST_CASE("AnalyticSolutionBarrier matches Haug Table 4.13 representive down-and-out put prices, Strike = 90, Barrier = 95, Vol. = 0.25 and 0.3  ", "[analytic][barrier][validation]")
{
    AnalyticSolutionBarrier BarrierPricer;
    REQUIRE(BarrierPricer.PriceOption(CreateBarrierAnalyticPut(90.0, Expiry, NumberOfDates, 95.0, Rebate), MarketData(Spot, InterestRate, DividendYield, 0.25)) == Approx(2.2798).margin(1e-4));
    REQUIRE(BarrierPricer.PriceOption(CreateBarrierAnalyticPut(90.0, Expiry, NumberOfDates, 95.0, Rebate), MarketData(Spot, InterestRate, DividendYield, 0.3)) == Approx(2.4170).margin(1e-4));
}

// Put,Strike >= Barrier
TEST_CASE("AnalyticSolutionBarrier matches Haug Table 4.13 representive down-and-out put prices, Strike = 100, Barrier = 95, Vol. 0.25 and 0.3 ", "[analytic][barrier][validation]")
{
    AnalyticSolutionBarrier BarrierPricer;
    REQUIRE(BarrierPricer.PriceOption(CreateBarrierAnalyticPut(100.0, Expiry, NumberOfDates, 95.0, Rebate), MarketData(Spot, InterestRate, DividendYield, 0.25)) == Approx(2.2947).margin(1e-4));
    REQUIRE(BarrierPricer.PriceOption(CreateBarrierAnalyticPut(100.0, Expiry, NumberOfDates, 95.0, Rebate), MarketData(Spot, InterestRate, DividendYield, 0.3)) == Approx(2.4258).margin(1e-4));
}

// Put, Strike << Barrier, value should reduce to rebate
TEST_CASE("AnalyticSolutionBarrier matches Haug Table 4.13 representive down-and-out put prices, Strike = 90, Barrier = 100, Vol. 0.25 and 0.3 ", "[analytic][barrier][validation]")
{
    AnalyticSolutionBarrier BarrierPricer;
    REQUIRE(BarrierPricer.PriceOption(CreateBarrierAnalyticPut(90.0, Expiry, NumberOfDates, 100.0, Rebate), MarketData(Spot, InterestRate, DividendYield, 0.25)) == Approx(3.000).margin(1e-4));
    REQUIRE(BarrierPricer.PriceOption(CreateBarrierAnalyticPut(90.0, Expiry, NumberOfDates, 100.0, Rebate), MarketData(Spot, InterestRate, DividendYield, 0.3)) == Approx(3.000).margin(1e-4));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET D - Error Handling Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// This will just check that the AnalyticSolutionBarrier throws an error when an invalid argument in passed into PriceOption

// Spot M Barrier
TEST_CASE("AnalyticSolutionBarrier throws when spot is at or below barrier", "[analytic][barrier][errors]")
{
    AnalyticSolutionBarrier BarrierPricer;
    REQUIRE_THROWS_AS(BarrierPricer.PriceOption(CreateBarrierAnalyticCall(100.0, 1.0, 12, 80.0, 0.0), MarketData(70.0, 0.05, 0.00, 0.20)), std::invalid_argument);
}

// Barrier > 0
TEST_CASE("AnalyticSolutionBarrier throws for non-positive barrier", "[analytic][barrier][errors]")
{
    AnalyticSolutionBarrier BarrierPricer;
    REQUIRE_THROWS_AS(BarrierPricer.PriceOption(CreateBarrierAnalyticCall(100.0, 1.0, 12, 0.0, 0.0), MarketData(100.0, 0.05, 0.00, 0.20)), std::invalid_argument);
}

// Strike > 0
TEST_CASE("AnalyticSolutionBarrier throws for non-positive strike", "[analytic][barrier][errors]")
{
    AnalyticSolutionBarrier BarrierPricer;
    REQUIRE_THROWS_AS(BarrierPricer.PriceOption(CreateBarrierAnalyticCall(0.0, 1.0, 12, 80.0, 0.0), MarketData(100.0, 0.05, 0.00, 0.20)), std::invalid_argument);
}

// Expiry > 0
TEST_CASE("AnalyticSolutionBarrier throws for non-positive expiry", "[analytic][barrier][errors]")
{
    AnalyticSolutionBarrier BarrierPricer;
    REQUIRE_THROWS_AS(BarrierPricer.PriceOption(CreateBarrierAnalyticCall(100.0, 0.0, 12, 80.0, 0.0), MarketData(100.0, 0.05, 0.00, 0.20)), std::invalid_argument);
}

// Volatility > 0
TEST_CASE("AnalyticSolutionBarrier throws for non-positive volatility", "[analytic][barrier][errors]")
{
    AnalyticSolutionBarrier BarrierPricer;
    REQUIRE_THROWS_AS(BarrierPricer.PriceOption(CreateBarrierAnalyticCall(100.0, 1.0, 12, 80.0, 0.0), MarketData(100.0, 0.05, 0.00, 0.0)), std::invalid_argument);
}

// Rebate > 0
TEST_CASE("AnalyticSolutionBarrier throws for negative rebate", "[analytic][barrier][errors]")
{
    AnalyticSolutionBarrier BarrierPricer;
    REQUIRE_THROWS_AS(BarrierPricer.PriceOption(CreateBarrierAnalyticCall(100.0, 1.0, 12, 80.0, -1.0), MarketData(100.0, 0.05, 0.00, 0.20)), std::invalid_argument);
}

// ExoticOption::ProductType = Barrier
TEST_CASE("AnalyticSolutionBarrier throws for wrong product type", "[analytic][barrier][errors]")
{
    AnalyticSolutionBarrier BarrierPricer;
    const ExoticOption TheWrongOption = ExoticOption::CreateLookback(100.0, 1.0, 12, true);

    REQUIRE_THROWS_AS(BarrierPricer.PriceOption(TheWrongOption, MarketData(100.0, 0.05, 0.00, 0.20)), std::invalid_argument);
}
