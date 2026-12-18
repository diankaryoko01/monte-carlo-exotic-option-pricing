#define CATCH_CONFIG_MAIN
#include "../extern/catch2/catch.hpp"

#include <cmath>
#include <numeric>
#include <vector>

#include "../Include/Payoff/PayOff.hpp"
#include "../Include/Payoff/PayOffBridge.hpp"
#include "../Include/Utils/CashFlow.hpp"

#include "../Include/Products/PathDependentGeometricAsian.hpp"
#include "../Include/PayOff/PayOffBridge.hpp"
#include "../Include/Apps/ExoticOption.hpp"
#include "../Include/Apps/ExoticMCPricer.hpp"
#include "../Include/Apps/ExoticAnalyticPricer.hpp"

// Shared functions and related inputs for unit tests

double GeometricMean(const std::vector<double> &Values)
{
    double LogSum = 0.0;

    for (std::size_t i = 0; i < Values.size(); ++i)
    {
        LogSum += std::log(Values[i]);
    }

    return std::exp(LogSum / Values.size());
}

PathDependentGeometricAsian CreateGeometricCall(const std::vector<double> &LookAtTimes,
                                                double DeliveryTime,
                                                double Strike)
{
    return PathDependentGeometricAsian(LookAtTimes, DeliveryTime, PayOffBridge(PayOffCall(Strike)));
}

PathDependentGeometricAsian CreateGeometricPut(const std::vector<double> &LookAtTimes,
                                               double DeliveryTime,
                                               double Strike)
{
    return PathDependentGeometricAsian(LookAtTimes, DeliveryTime, PayOffBridge(PayOffPut(Strike)));
}

// Helper to run CashFlows() and return the populated vector
std::vector<CashFlow> GetGeometricCashFlows(const PathDependentGeometricAsian &TheGeometricAsian,
                                            const std::vector<double> &SpotValues)
{
    std::vector<CashFlow> GeneratedFlows(TheGeometricAsian.MaxNumberOfCashFlows());
    TheGeometricAsian.CashFlows(SpotValues, GeneratedFlows);
    return GeneratedFlows;
}

// Unit Test Data parameters: uses quarterly fixing, one-year delivery for ease

const std::vector<double> GeometricTimes = {0.25, 0.5, 0.75};
const double GeometricDeliveryTime = 1.0;
const double GeometricStrike = 100.0;

// Shared MarketData and SimParams input for Unit Tests

MarketData TheGeometricMarketData{
    TheGeometricMarketData.Spot = 100,
    TheGeometricMarketData.InterestRate = 0.05,
    TheGeometricMarketData.DividendYield = 0.02,
    TheGeometricMarketData.Volatility = 0.2,
};

ExoticMCPricer::SimParams TheGeometricSimParams{
    TheGeometricSimParams.NumberOfDates = 12,                                                   // NumberOfDates,
    TheGeometricSimParams.NumberOfPaths = 100000,                                               // NumberOfPaths
    TheGeometricSimParams.GeneratorType = ExoticMCPricer::RandomGeneratorType::MersenneTwister, // RNG Type: MersenneTwister, Park Miller
    TheGeometricSimParams.VRType = ExoticMCPricer::VarianceReductionType::None,                 // VRType: None, AntiThetic, MomentMatching, Stratified
};

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET A - Interface Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// Verify that the objects reports its structural info. correctly. The MC engine reads these values
// to set up the path generation and discount factor lookups

TEST_CASE("GeometricAsian MaxNumberOfCashFlows returnd 1", "[asian][geometric][interface]")
{
    const auto TheGeometricAsian = CreateGeometricCall(GeometricTimes, GeometricDeliveryTime, GeometricStrike);
    REQUIRE(TheGeometricAsian.MaxNumberOfCashFlows() == 1u);
}

// PossibleCashFlowTimes() should ocntain exactly one entry equal to the delivery time.
// If these two are not equal the engine will not look up the correct discount factor.

TEST_CASE("GeometricAsian PossibleCashFlowTimes returns delivery times", "[asian][geometric][interface]")

{
    const auto DeliveryTime = 2.0;
    const auto TheGeometricAsian = CreateGeometricCall(GeometricTimes, DeliveryTime, GeometricStrike);

    REQUIRE(TheGeometricAsian.PossibleCashFlowTimes().size() == 1u);
    REQUIRE(TheGeometricAsian.PossibleCashFlowTimes()[0] == DeliveryTime);
}

// GetLookAtTimes() tells the path generator which dates to simulate. It must exactly reproduce the constructors inputs then
TEST_CASE("GeometricAsian GetLookAtTimes matches the construor's inputs", "[asian][geometric][interface]")

{
    const auto TheGeometricAsian = CreateGeometricCall(GeometricTimes, GeometricDeliveryTime, GeometricStrike);
    const auto TheStoredTimes = TheGeometricAsian.GetLookAtTimes();

    REQUIRE(TheStoredTimes.size() == GeometricTimes.size());

    for (std::size_t i = 0; i < GeometricTimes.size(); ++i)
    {
        REQUIRE(TheStoredTimes[i] == GeometricTimes[i]);
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET B - Geometric Averaging and Payoff Logic Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// Each test is designed so that a specific wrong implementation generates a clearly wrong answer

// Geometric mean = sqrt(50*200) = 100 exactly.
// Arithmetic mean = 125
// Call struck at 110: geo_payoff = 0.0, arithmetic_payoff = 15.
TEST_CASE("GeometricAsian payoff uses geometric mean not geometric mean", "[asian][geometric][averaging]")
{
    const std::vector<double> SpotValues = {50.0, 200.0};
    const std::vector<double> LookAtTimes = {0.5, 1.0};

    const auto TheGeometricAsian = CreateGeometricCall(LookAtTimes, GeometricDeliveryTime, 110.0);

    REQUIRE(GetGeometricCashFlows(TheGeometricAsian, SpotValues)[0].Amount == 0.0);
}

// Spots have geo_mean of approx 99.666  but sum to 300.0
// Call struck at 290 --> payoff 0 on geo_mean, 10 on sum.

TEST_CASE("GeometricAsian payoff uses the geometric mean not the sum", "[asian[geometric][averaging]")
{
    const std::vector<double> SpotValues = {90.0, 100.0, 110.0};
    const auto TheGeometricAsian = CreateGeometricCall(GeometricTimes, GeometricDeliveryTime, 290.0);

    REQUIRE(GetGeometricCashFlows(TheGeometricAsian, SpotValues)[0].Amount == 0.0);
}

// Geo_mean = cbrt(50 * 50 * 200) ~ 79.37
// final fixing = 200
// Call with strike 90, geo_payoff = 0.0, payoff_on_final = 110

TEST_CASE("GeometricAsian payoff uses the geometric mean not the final fixing", "[asian[geometric][averaging]")
{
    const std::vector<double> SpotValues = {50.0, 50.0, 200.0};
    const auto TheGeometricAsian = CreateGeometricCall(GeometricTimes, GeometricDeliveryTime, 90.0);

    REQUIRE(GetGeometricCashFlows(TheGeometricAsian, SpotValues)[0].Amount == 0.0);
}

// ITM Call
TEST_CASE("GeometricAsian call payoff is correct when in the money", "[asian[geometric][payoff]")
{
    const std::vector<double> SpotValues = {100.0, 110.0, 120.0};
    const double ExpectedPayoff = std::max(GeometricMean(SpotValues) - GeometricStrike, 0.0);

    const auto TheGeometricAsian = CreateGeometricCall(GeometricTimes, GeometricDeliveryTime, GeometricStrike);
    REQUIRE(GetGeometricCashFlows(TheGeometricAsian, SpotValues)[0].Amount == ExpectedPayoff);
}

// OTM Call; Geo_mean  <  100 = Strike --> payoff = 0
TEST_CASE("GeometricAsian call payoff is zero when out of the money", "[asian[geometric][payoff]")
{
    const std::vector<double> SpotValues = {80.0, 90.0, 100.0};
    const auto TheGeometricAsian = CreateGeometricCall(GeometricTimes, GeometricDeliveryTime, GeometricStrike);

    REQUIRE(GetGeometricCashFlows(TheGeometricAsian, SpotValues)[0].Amount == 0.0);
}

// ITM Put
TEST_CASE("GeometricAsian put payoff is correct when in the money", "[asian[geometric][payoff]")
{
    const std::vector<double> SpotValues = {80.0, 85.0, 90.0};
    const double ExpectedPayoff = std::max(GeometricStrike - GeometricMean(SpotValues), 0.0);

    const auto TheGeometricAsian = CreateGeometricPut(GeometricTimes, GeometricDeliveryTime, GeometricStrike);
    REQUIRE(GetGeometricCashFlows(TheGeometricAsian, SpotValues)[0].Amount == ExpectedPayoff);
}

// ATM Geometric Asian Option
// If all fixing are equal to the strike exactly, the geometric mean equals the strike
// exactly and both call and puts payoffs should be 0
TEST_CASE("Both GeometricAsian payoffs are zero when average equals the strike", "[asian][geometric][payoff]")
{
    const std::vector<double> SpotValues = {100.0, 100.0, 100.0};
    const auto TheGeometricAsianCall = CreateGeometricCall(GeometricTimes, GeometricDeliveryTime, GeometricStrike);
    const auto TheGeometricAsianPut = CreateGeometricPut(GeometricTimes, GeometricDeliveryTime, GeometricStrike);

    REQUIRE(GetGeometricCashFlows(TheGeometricAsianCall, SpotValues)[0].Amount == Approx(0.0).margin(1e-12));
    REQUIRE(GetGeometricCashFlows(TheGeometricAsianPut, SpotValues)[0].Amount == Approx(0.0).margin(1e-12));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET C - Cashflow Output Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////

// CashFlows() should report that it populated exactly one cashflow.
// If this is were wrong, the pricing engine could ignore the payoff entirely
TEST_CASE("GeometricAsian Cashflows return 1", "[asian][geometric][contract]")
{
    const auto TheGeometricAsian = CreateGeometricCall(GeometricTimes, GeometricDeliveryTime, GeometricStrike);
    std::vector<CashFlow> GenerateFlows(1);

    REQUIRE(TheGeometricAsian.CashFlows({100.0, 100.0, 100.0}, GenerateFlows) == 1u);
}

// TimeIndex 0 maps to PossibleCashFlowTimes()[0] which is the DeliveryTime
// Any other index would look up the wrong entry to calculate the discount factor
TEST_CASE("GeometricAsian GeneratedFlows TimeIndex is 0 ", "[asian][geometric][contract]")
{
    const auto TheGeometricAsian = CreateGeometricCall(GeometricTimes, GeometricDeliveryTime, GeometricStrike);

    const auto GeneratedFlows = GetGeometricCashFlows(TheGeometricAsian, {100.0, 100.0, 100.0});

    REQUIRE(GeneratedFlows[0].TimeIndex == 0u);
}

// The Amount field must equal the payoff evaluated at the geometric mean. This is the primary output of the class
// This is an identical test to the Call Payoff tests but has been included here for completeness of full testing methodology
TEST_CASE("GeometricAsian GeneratedFlows Amount equals payoff at mean", "[asian[geometric][contract]")
{
    const std::vector<double> SpotValues = {95.0, 105.0, 110.0};
    const double ExpectedPayoff = std::max(GeometricMean(SpotValues) - GeometricStrike, 0.0);

    const auto TheGeometricAsian = CreateGeometricCall(GeometricTimes, GeometricDeliveryTime, GeometricStrike);
    REQUIRE(GetGeometricCashFlows(TheGeometricAsian, SpotValues)[0].Amount == ExpectedPayoff);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET D - Mathematical Properities Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////

// Option payoffs should always >= 0 by construction
// Tested for both ITM and OTM calls and puts
TEST_CASE("GeometricAsian payoff should always be non-negative for calls and puts", "[asian][geometric][properties]")
{
    const std::vector<std::vector<double>> TestSpotPaths{{70.0, 80.0, 90.0},
                                                         {90.0, 80.0, 70.0},
                                                         {100.0, 100.0, 100.0},
                                                         {110.0, 120.0, 130.0},
                                                         {130.0, 120.0, 110.0}};

    const auto TheGeometricAsianCall = CreateGeometricCall(GeometricTimes, GeometricDeliveryTime, GeometricStrike);
    const auto TheGeometricAsianPut = CreateGeometricPut(GeometricTimes, GeometricDeliveryTime, GeometricStrike);

    for (const auto &SpotValues : TestSpotPaths)
    {
        REQUIRE(GetGeometricCashFlows(TheGeometricAsianCall, SpotValues)[0].Amount >= 0);
        REQUIRE(GetGeometricCashFlows(TheGeometricAsianPut, SpotValues)[0].Amount >= 0);
    }
}

// Monotonicity of call prices: raising one fixing increases the geo_mean which should only increase or maintain the call payoff
TEST_CASE("Increasing the fixing should not decease the call payoff", "[asian][geometric][properties]")
{
    const std::vector<double> SpotValues = {95.0, 100.0, 105.0};
    const std::vector<double> ShiftedSpotValues = {95.0, 100.0, 110.0};

    const auto TheGeometricAsianCall = CreateGeometricCall(GeometricTimes, GeometricDeliveryTime, GeometricStrike);

    const double OriginalPrice = GetGeometricCashFlows(TheGeometricAsianCall, SpotValues)[0].Amount;
    const double ShiftedPrice = GetGeometricCashFlows(TheGeometricAsianCall, ShiftedSpotValues)[0].Amount;

    REQUIRE(ShiftedPrice >= OriginalPrice);
}

// Monotonicity of put prices: raising one fixing increases the geo_mean which should only decrease or maintain the put payoff
TEST_CASE("Increasing the fixing should not increase the put payoff", "[asian][geometric][properties]")
{
    const std::vector<double> SpotValues = {80.0, 85.0, 90.0};
    const std::vector<double> ShiftedSpotValues = {80.0, 85.0, 105.0};

    const auto TheGeometricAsianPut = CreateGeometricPut(GeometricTimes, GeometricDeliveryTime, GeometricStrike);

    const double OriginalPrice = GetGeometricCashFlows(TheGeometricAsianPut, SpotValues)[0].Amount;
    const double ShiftedPrice = GetGeometricCashFlows(TheGeometricAsianPut, ShiftedSpotValues)[0].Amount;

    REQUIRE(ShiftedPrice <= OriginalPrice);
}

TEST_CASE("Single fixing date reduces to vanilla call payoff", "[asian][arthimetic][properties]")
{
    const double Spot = 115.0;

    const auto TheGeometricAsianCall = CreateGeometricCall({0.5}, GeometricDeliveryTime, GeometricStrike);

    REQUIRE(GetGeometricCashFlows(TheGeometricAsianCall, {Spot})[0].Amount == Approx(std::max(Spot - GeometricStrike, 0.0)).epsilon(1e-12));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET E - Clone/Polymorphism Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////

// clone() should return use a copy of the path-dependent products and should not be empty
TEST_CASE("GeometricAsian clone returns a non-null pointer", "[asian][geometric][poly]")
{
    const auto TheGeometricAsian = CreateGeometricCall(GeometricTimes, GeometricDeliveryTime, GeometricStrike);

    PathDependent *CloneGeometricAsian = TheGeometricAsian.clone();

    REQUIRE(CloneGeometricAsian != nullptr);

    delete CloneGeometricAsian;
}

// any cloned object must produces the same payoffs as the original for any given path and
// report all the same interface values
TEST_CASE("GeometricAsian clone object has identical interface and payoff", "[asian][geometric][poly]")

{
    const auto TheGeometricAsian = CreateGeometricCall(GeometricTimes, GeometricDeliveryTime, GeometricStrike);

    PathDependent *CloneGeometricAsian = TheGeometricAsian.clone();

    REQUIRE(CloneGeometricAsian->MaxNumberOfCashFlows() == TheGeometricAsian.MaxNumberOfCashFlows());
    REQUIRE(CloneGeometricAsian->PossibleCashFlowTimes()[0] == TheGeometricAsian.PossibleCashFlowTimes()[0]);

    const std::vector<double> SpotValues = {95.0, 105.0, 115.0};

    std::vector<CashFlow> OriginalFlows(1), ClonedFlows(1);

    TheGeometricAsian.CashFlows(SpotValues, OriginalFlows);
    CloneGeometricAsian->CashFlows(SpotValues, ClonedFlows);

    REQUIRE(ClonedFlows[0].Amount == OriginalFlows[0].Amount);

    delete CloneGeometricAsian;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET F - Validation against AnalyticSolution Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////

// Note we check that the MCPrice is withing 2.58 (3 s.d.) * StandardError + 0.02 (abs. buffer) to be consistent with the ArthimeticAsian Test
// Even though GeometricAsian options has a know closed form discrete monitoring true solution

// ATM Call
TEST_CASE("GeometricAsian validation of ATM call MC price is within 2.58 (3 s.d.) * SE + 0.02 (abs buffer) of AnalyticSolutionGeometricAsian", "[asian][geometric][validiation]")
{
    const auto TheGeometricOption = ExoticOption::CreateGeometricAsian(100.0, 1.0, 12, true);

    ExoticMCPricer::SimParams CurrentSimParams = TheGeometricSimParams;
    CurrentSimParams.NumberOfDates = 252;

    const auto MCResults = ExoticMCPricer::PriceMCSimulation(TheGeometricOption, TheGeometricMarketData, CurrentSimParams);
    double AnalyticPrice = ExoticAnalyticPricer::PriceAnalyticSolution(TheGeometricOption, TheGeometricMarketData);

    REQUIRE(std::fabs(MCResults.Mean - AnalyticPrice) <= 2.58 * MCResults.StandardError + 0.02);
}

// OTM Call
TEST_CASE("GeometricAsian validation of ITM call MC price is within 2.58 (3 s.d.) * SE + 0.02 (abs buffer) of AnalyticSolutionGeometricAsian", "[asian][geometric][validiation]")
{
    const auto TheGeometricOption = ExoticOption::CreateGeometricAsian(80.0, 1.0, 12, true);

    ExoticMCPricer::SimParams CurrentSimParams = TheGeometricSimParams;
    CurrentSimParams.NumberOfDates = 252;

    const auto MCResults = ExoticMCPricer::PriceMCSimulation(TheGeometricOption, TheGeometricMarketData, CurrentSimParams);
    double AnalyticPrice = ExoticAnalyticPricer::PriceAnalyticSolution(TheGeometricOption, TheGeometricMarketData);

    REQUIRE(std::fabs(MCResults.Mean - AnalyticPrice) <= 2.58 * MCResults.StandardError + 0.02);
}

// ITM Call
TEST_CASE("GeometricAsian validation of OTM call MC price is within 2.58 (3 s.d.) * SE + 0.02 (abs buffer) of AnalyticSolutionGeometricAsian", "[asian][geometric][validiation]")
{
    const auto TheGeometricOption = ExoticOption::CreateGeometricAsian(120.0, 1.0, 12, true);

    ExoticMCPricer::SimParams CurrentSimParams = TheGeometricSimParams;
    CurrentSimParams.NumberOfDates = 252;

    const auto MCResults = ExoticMCPricer::PriceMCSimulation(TheGeometricOption, TheGeometricMarketData, CurrentSimParams);
    double AnalyticPrice = ExoticAnalyticPricer::PriceAnalyticSolution(TheGeometricOption, TheGeometricMarketData);

    REQUIRE(std::fabs(MCResults.Mean - AnalyticPrice) <= 2.58 * MCResults.StandardError + 0.02);
}

// ATM Put
TEST_CASE("GeometricAsian validation of ATM put MC price is within 2.58 (3 s.d.) * SE + 0.02 (abs buffer) of AnalyticSolutionGeometricAsian", "[asian][geometric][validiation]")
{
    const auto TheGeometricOption = ExoticOption::CreateGeometricAsian(100.0, 1.0, 12, false);

    ExoticMCPricer::SimParams CurrentSimParams = TheGeometricSimParams;
    CurrentSimParams.NumberOfDates = 252;

    const auto MCResults = ExoticMCPricer::PriceMCSimulation(TheGeometricOption, TheGeometricMarketData, CurrentSimParams);
    double AnalyticPrice = ExoticAnalyticPricer::PriceAnalyticSolution(TheGeometricOption, TheGeometricMarketData);

    REQUIRE(std::fabs(MCResults.Mean - AnalyticPrice) <= 2.58 * MCResults.StandardError + 0.02);
}

// ITM Put
TEST_CASE("GeometricAsian validation of ITM put MC price is within 2.58 (3 s.d.) * SE + 0.02 (abs buffer) of AnalyticSolutionGeometricAsian", "[asian][geometric][validiation]")
{
    const auto TheGeometricOption = ExoticOption::CreateGeometricAsian(80.0, 1.0, 12, false);

    ExoticMCPricer::SimParams CurrentSimParams = TheGeometricSimParams;
    CurrentSimParams.NumberOfDates = 252;

    const auto MCResults = ExoticMCPricer::PriceMCSimulation(TheGeometricOption, TheGeometricMarketData, CurrentSimParams);
    double AnalyticPrice = ExoticAnalyticPricer::PriceAnalyticSolution(TheGeometricOption, TheGeometricMarketData);

    REQUIRE(std::fabs(MCResults.Mean - AnalyticPrice) <= 2.58 * MCResults.StandardError + 0.02);
}

// OTM Put
TEST_CASE("GeometricAsian validation of OTM put MC price is within 2.58 (3 s.d.) * SE + 0.02 (abs buffer) of AnalyticSolutionGeometricAsian", "[asian][geometric][validiation]")
{
    const auto TheGeometricOption = ExoticOption::CreateGeometricAsian(120.0, 1.0, 12, false);

    ExoticMCPricer::SimParams CurrentSimParams = TheGeometricSimParams;
    CurrentSimParams.NumberOfDates = 252;

    const auto MCResults = ExoticMCPricer::PriceMCSimulation(TheGeometricOption, TheGeometricMarketData, CurrentSimParams);
    double AnalyticPrice = ExoticAnalyticPricer::PriceAnalyticSolution(TheGeometricOption, TheGeometricMarketData);

    REQUIRE(std::fabs(MCResults.Mean - AnalyticPrice) <= 2.58 * MCResults.StandardError + 0.02);
}
