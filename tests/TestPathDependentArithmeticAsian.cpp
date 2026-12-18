#define CATCH_CONFIG_MAIN
#include "../extern/catch2/catch.hpp"

#include <cmath>
#include <numeric>
#include <vector>

#include "../Include/Payoff/PayOff.hpp"
#include "../Include/Payoff/PayOffBridge.hpp"
#include "../Include/Utils/CashFlow.hpp"

#include "../Include/Products/PathDependentArithmeticAsian.hpp"
#include "../Include/PayOff/PayOffBridge.hpp"
#include "../Include/Apps/ExoticOption.hpp"
#include "../Include/Apps/ExoticMCPricer.hpp"
#include "../Include/Apps/ExoticAnalyticPricer.hpp"

// Shared functions and related inputs for unit tests

double ArithmeticMean(const std::vector<double> &Values)
{
    double Sum = 0.0;

    for (std::size_t i = 0; i < Values.size(); ++i)
    {
        Sum += Values[i];
    }

    return Sum / Values.size();
}

PathDependentArithmeticAsian CreateArithmeticCall(const std::vector<double> &LookAtTimes,
                                                  double DeliveryTime,
                                                  double Strike)
{
    return PathDependentArithmeticAsian(LookAtTimes, DeliveryTime, PayOffBridge(PayOffCall(Strike)));
}

PathDependentArithmeticAsian CreateArithmeticPut(const std::vector<double> &LookAtTimes,
                                                 double DeliveryTime,
                                                 double Strike)
{
    return PathDependentArithmeticAsian(LookAtTimes, DeliveryTime, PayOffBridge(PayOffPut(Strike)));
}

// Helper to run CashFlows() and return the populated vector
std::vector<CashFlow> GetArithmeticCashFlows(const PathDependentArithmeticAsian &TheArithmeticAsian,
                                             const std::vector<double> &SpotValues)
{
    std::vector<CashFlow> GeneratedFlows(TheArithmeticAsian.MaxNumberOfCashFlows());
    TheArithmeticAsian.CashFlows(SpotValues, GeneratedFlows);
    return GeneratedFlows;
}

// Unit Test Data parameters: uses quarterly fixing, one-year delivery for ease

const std::vector<double> ArithmeticTimes = {0.25, 0.5, 0.75};
const double ArithmeticDeliveryTime = 1.0;
const double ArithmeticStrike = 100.0;

// Shared MarketData and SimParams input for Unit Tests

MarketData TheArithmeticMarketData{
    TheArithmeticMarketData.Spot = 100,
    TheArithmeticMarketData.InterestRate = 0.05,
    TheArithmeticMarketData.DividendYield = 0.02,
    TheArithmeticMarketData.Volatility = 0.2,
};

ExoticMCPricer::SimParams TheArithmeticSimParams{
    TheArithmeticSimParams.NumberOfDates = 12,                                                   // NumberOfDates,
    TheArithmeticSimParams.NumberOfPaths = 100000,                                               // NumberOfPaths
    TheArithmeticSimParams.GeneratorType = ExoticMCPricer::RandomGeneratorType::MersenneTwister, // RNG Type: MersenneTwister, Park Miller
    TheArithmeticSimParams.VRType = ExoticMCPricer::VarianceReductionType::None,                 // VRType: None, AntiThetic, MomentMatching, Stratified
};

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET A - Interface Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// Verify that the objects reports its structural info. correctly. The MC engine reads these values
// to set up the path generation and discount factor lookups

TEST_CASE("ArithmeticAsian MaxNumberOfCashFlows returnd 1", "[asian][arithmetic][interface]")
{
    const auto TheArithmeticAsian = CreateArithmeticCall(ArithmeticTimes, ArithmeticDeliveryTime, ArithmeticStrike);
    REQUIRE(TheArithmeticAsian.MaxNumberOfCashFlows() == 1u);
}

// PossibleCashFlowTimes() should ocntain exactly one entry equal to the delivery time.
// If these two are not equal the engine will not look up the correct discount factor.
TEST_CASE("ArithmeticAsian PossibleCashFlowTimes returns delivery times", "[asian][arithmetic][interface]")

{
    const auto DeliveryTime = 2.0;
    const auto TheArithmeticAsian = CreateArithmeticCall(ArithmeticTimes, DeliveryTime, ArithmeticStrike);

    REQUIRE(TheArithmeticAsian.PossibleCashFlowTimes().size() == 1u);
    REQUIRE(TheArithmeticAsian.PossibleCashFlowTimes()[0] == DeliveryTime);
}

// GetLookAtTimes() tells the path generator which dates to simulate. It must exactly reproduce the constructors inputs then
TEST_CASE("ArithmeticAsian GetLookAtTimes matches the construor's inputs", "[asian][arithmetic][interface]")

{
    const auto TheArithmeticAsian = CreateArithmeticCall(ArithmeticTimes, ArithmeticDeliveryTime, ArithmeticStrike);
    const auto TheStoredTimes = TheArithmeticAsian.GetLookAtTimes();

    REQUIRE(TheStoredTimes.size() == ArithmeticTimes.size());

    for (std::size_t i = 0; i < ArithmeticTimes.size(); ++i)
    {
        REQUIRE(TheStoredTimes[i] == ArithmeticTimes[i]);
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET B - Arithmetic Averaging and Payoff Logic Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// Each test is designed so that a specific wrong implementation generates a clearly wrong answer

// Spots have mean 100.0 but sum to 300.0
// Call struck at 90 --> payoff 10 on mean, 210 on sum.
// Fails if the loop sums without dividing by NumberOFDates

TEST_CASE("ArithmeticAsian payoff uses the mean not the sum", "[asian[arithmetic][averaging]")
{
    const std::vector<double> SpotValues = {90.0, 100.0, 110.0};
    const auto TheArithmeticAsian = CreateArithmeticCall(ArithmeticTimes, ArithmeticDeliveryTime, 90.0);

    REQUIRE(GetArithmeticCashFlows(TheArithmeticAsian, SpotValues)[0].Amount == 10.0);
}

// Spots mean  = 100 < 100 = Strike --> payoff = 0.0
// Final Spot = 130 > 100 = Strile --> payoff on final spot would be 20.0 (hence wrong)

TEST_CASE("ArithmeticAsian payoff uses the mean not the final fixing", "[asian[arithmetic][averaging]")
{
    const std::vector<double> SpotValues = {70.0, 100.0, 130.0};
    const auto TheArithmeticAsian = CreateArithmeticCall(ArithmeticTimes, ArithmeticDeliveryTime, 110.0);

    REQUIRE(GetArithmeticCashFlows(TheArithmeticAsian, SpotValues)[0].Amount == 0.0);
}

// ITM Call; Mean = 110 > 100 = Strike --> payoff = 10
TEST_CASE("ArithmeticAsian call payoff is correct when in the money", "[asian[arithmetic][payoff]")
{
    const std::vector<double> SpotValues = {100.0, 110.0, 120.0};
    const double ExpectedPayoff = std::max(ArithmeticMean(SpotValues) - ArithmeticStrike, 0.0);

    const auto TheArithmeticAsian = CreateArithmeticCall(ArithmeticTimes, ArithmeticDeliveryTime, ArithmeticStrike);
    REQUIRE(GetArithmeticCashFlows(TheArithmeticAsian, SpotValues)[0].Amount == ExpectedPayoff);
}

// OTM Call; Mean = 90 <  100 = Strike --> payoff = 0
TEST_CASE("ArithmeticAsian call payoff is zero when out of the money", "[asian[arithmetic][payoff]")
{
    const std::vector<double> SpotValues = {80.0, 90.0, 100.0};
    const auto TheArithmeticAsian = CreateArithmeticCall(ArithmeticTimes, ArithmeticDeliveryTime, ArithmeticStrike);

    REQUIRE(GetArithmeticCashFlows(TheArithmeticAsian, SpotValues)[0].Amount == 0.0);
}

// ITM Put; Mean = 85 < 100 = Strike --> payoff = 15
TEST_CASE("ArithmeticAsian put payoff is correct when in the money", "[asian[arithmetic][payoff]")
{
    const std::vector<double> SpotValues = {80.0, 85.0, 90.0};
    const double ExpectedPayoff = std::max(ArithmeticStrike - ArithmeticMean(SpotValues), 0.0);

    const auto TheArithmeticAsian = CreateArithmeticPut(ArithmeticTimes, ArithmeticDeliveryTime, ArithmeticStrike);
    REQUIRE(GetArithmeticCashFlows(TheArithmeticAsian, SpotValues)[0].Amount == ExpectedPayoff);
}

// ATM Arithmetic Asian Option mean=strike=100, therefore both call and put must = 0
TEST_CASE("Both ArithmeticAsian payoffs are zero when avaerage equals the strike", "[asian[arithmetic][payoff]")
{
    const std::vector<double> SpotValues = {90.0, 100.0, 110.0};
    const auto TheArithmeticAsianCall = CreateArithmeticCall(ArithmeticTimes, ArithmeticDeliveryTime, ArithmeticStrike);
    const auto TheArithmeticAsianPut = CreateArithmeticPut(ArithmeticTimes, ArithmeticDeliveryTime, ArithmeticStrike);

    REQUIRE(GetArithmeticCashFlows(TheArithmeticAsianCall, SpotValues)[0].Amount == 0.0);
    REQUIRE(GetArithmeticCashFlows(TheArithmeticAsianPut, SpotValues)[0].Amount == 0.0);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET C - Cashflow Output Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////

// CashFlows() should report that it populated exactly one cashflow.
// If this is were wrong, the pricing engine could ignore the payoff entirely
TEST_CASE("ArithmeticAsian Cashflows return 1", "[asian][arithmetic][contract]")
{
    const auto TheArithmeticAsian = CreateArithmeticCall(ArithmeticTimes, ArithmeticDeliveryTime, ArithmeticStrike);
    std::vector<CashFlow> GenerateFlows(1);

    REQUIRE(TheArithmeticAsian.CashFlows({100.0, 100.0, 100.0}, GenerateFlows) == 1u);
}

// TimeIndex 0 maps to PossibleCashFlowTimes()[0] which is the DeliveryTime
// Any other index would look up the wrong entry to calculate the discount factor
TEST_CASE("ArithmeticAsian GeneratedFlows TimeIndex is 0 ", "[asian][arithmetic][contract]")
{
    const auto TheArithmeticAsian = CreateArithmeticCall(ArithmeticTimes, ArithmeticDeliveryTime, ArithmeticStrike);

    const auto GeneratedFlows = GetArithmeticCashFlows(TheArithmeticAsian, {100.0, 100.0, 100.0});

    REQUIRE(GeneratedFlows[0].TimeIndex == 0u);
}

// The Amount field must equal the payoff evaluated at the arithmetic mean. This is the primary output of the class
// This is an indentical test to the Call Payoff tests but has been included here for completeness of full testing methodology
TEST_CASE("ArithmeticAsian GeneratedFlows Amount equals payoff at mean", "[asian[arithmetic][contract]")
{
    const std::vector<double> SpotValues = {95.0, 105.0, 110.0};
    const double ExpectedPayoff = std::max(ArithmeticMean(SpotValues) - ArithmeticStrike, 0.0);

    const auto TheArithmeticAsian = CreateArithmeticCall(ArithmeticTimes, ArithmeticDeliveryTime, ArithmeticStrike);
    REQUIRE(GetArithmeticCashFlows(TheArithmeticAsian, SpotValues)[0].Amount == ExpectedPayoff);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET D - Mathematical Properities Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////

// Option payoffs should always >= 0 by construction
// Tested for both ITM and OTM calls and puts
TEST_CASE("ArithmeticAsian payoff should always be non-negative for calls and puts", "[asian][arithmetic][properties]")
{
    const std::vector<std::vector<double>> TestSpotPaths{{70.0, 80.0, 90.0},
                                                         {90.0, 80.0, 70.0},
                                                         {100.0, 100.0, 100.0},
                                                         {110.0, 120.0, 130.0},
                                                         {130.0, 120.0, 110.0}};

    const auto TheArithmeticAsianCall = CreateArithmeticCall(ArithmeticTimes, ArithmeticDeliveryTime, ArithmeticStrike);
    const auto TheArithmeticAsianPut = CreateArithmeticPut(ArithmeticTimes, ArithmeticDeliveryTime, ArithmeticStrike);

    for (const auto &SpotValues : TestSpotPaths)
    {
        REQUIRE(GetArithmeticCashFlows(TheArithmeticAsianCall, SpotValues)[0].Amount >= 0);
        REQUIRE(GetArithmeticCashFlows(TheArithmeticAsianPut, SpotValues)[0].Amount >= 0);
    }
}

// Monotonicity of call prices: raising one fixing increases the mean which should only increase or maintain the call payoff
TEST_CASE("Increasing the fixing should not decease the call payoff", "[asian][arithmetic][properties]")
{
    const std::vector<double> SpotValues = {95.0, 100.0, 105.0};
    const std::vector<double> ShiftedSpotValues = {95.0, 100.0, 110.0};

    const auto TheArithmeticAsianCall = CreateArithmeticCall(ArithmeticTimes, ArithmeticDeliveryTime, ArithmeticStrike);

    const double OriginalPrice = GetArithmeticCashFlows(TheArithmeticAsianCall, SpotValues)[0].Amount;
    const double ShiftedPrice = GetArithmeticCashFlows(TheArithmeticAsianCall, ShiftedSpotValues)[0].Amount;

    REQUIRE(ShiftedPrice >= OriginalPrice);
}

// Monotonicity of put prices: raising one fixing increases the mean which should only decrease or maintain the put payoff
TEST_CASE("Increasing the fixing should not increase the put payoff", "[asian][arithmetic][properties]")
{
    const std::vector<double> SpotValues = {80.0, 85.0, 90.0};
    const std::vector<double> ShiftedSpotValues = {80.0, 85.0, 105.0};

    const auto TheArithmeticAsianPut = CreateArithmeticPut(ArithmeticTimes, ArithmeticDeliveryTime, ArithmeticStrike);

    const double OriginalPrice = GetArithmeticCashFlows(TheArithmeticAsianPut, SpotValues)[0].Amount;
    const double ShiftedPrice = GetArithmeticCashFlows(TheArithmeticAsianPut, ShiftedSpotValues)[0].Amount;

    REQUIRE(ShiftedPrice <= OriginalPrice);
}

TEST_CASE("Single fixing date reduces to vanilla call payoff", "[asian][arthimetic][properties]")
{
    const double Spot = 115.0;

    const auto TheArithmeticAsianCall = CreateArithmeticCall({0.5}, ArithmeticDeliveryTime, ArithmeticStrike);

    REQUIRE(GetArithmeticCashFlows(TheArithmeticAsianCall, {Spot})[0].Amount == std::max(Spot - ArithmeticStrike, 0.0));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET E - Clone/Polymorphism Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////

// clone() should return use a copy of the path-dependent products and should not be empty
TEST_CASE("ArithmeticAsian clone returns a non-null pointer", "[asian][arithmetic][poly]")
{
    const auto TheArithmeticAsian = CreateArithmeticCall(ArithmeticTimes, ArithmeticDeliveryTime, ArithmeticStrike);

    PathDependent *CloneArithmeticAsian = TheArithmeticAsian.clone();

    REQUIRE(CloneArithmeticAsian != nullptr);

    delete CloneArithmeticAsian;
}

// any cloned object must produces the same payoffs as the original for any given path and
// report all the same interface values
TEST_CASE("ArithmeticAsian clone object has identical interface and payoff", "[asian][arithmetic][poly]")

{
    const auto TheArithmeticAsian = CreateArithmeticCall(ArithmeticTimes, ArithmeticDeliveryTime, ArithmeticStrike);

    PathDependent *CloneArithmeticAsian = TheArithmeticAsian.clone();

    REQUIRE(CloneArithmeticAsian->MaxNumberOfCashFlows() == TheArithmeticAsian.MaxNumberOfCashFlows());
    REQUIRE(CloneArithmeticAsian->PossibleCashFlowTimes()[0] == TheArithmeticAsian.PossibleCashFlowTimes()[0]);

    const std::vector<double> SpotValues = {95.0, 105.0, 115.0};

    std::vector<CashFlow> OriginalFlows(1), ClonedFlows(1);

    TheArithmeticAsian.CashFlows(SpotValues, OriginalFlows);
    CloneArithmeticAsian->CashFlows(SpotValues, ClonedFlows);

    REQUIRE(ClonedFlows[0].Amount == OriginalFlows[0].Amount);

    delete CloneArithmeticAsian;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET F - Validation against AnalyticSolution Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////

// Note we check that the MCPrice is withing 2.58 (3 s.d.) * StandardError + 0.02 (abs. buffer)
// As we use Levy (1997) and Haug et al. (2003) approximation for the discrete-time Analytic Asian solution
// So we are checking here for sufficient covergence to the approximate solution but better overgence to
// this approximation would require increasing both NumberOfPaths, NumberOfDates and imploying further variation
// reduction techniques.

// ATM Call
TEST_CASE("ArithmeticAsian validation of ATM call MC price is within 2.58 (3 s.d.) * SE + 0.02 (abs buffer) of AnalyticSolutionArithmeticAsian", "[asian][arithmetic][validiation]")
{
    const auto TheArithmeticOption = ExoticOption::CreateArithmeticAsian(100.0, 1.0, 252, true);

    ExoticMCPricer::SimParams CurrentSimParams = TheArithmeticSimParams;
    CurrentSimParams.NumberOfDates = 252;

    const auto MCResults = ExoticMCPricer::PriceMCSimulation(TheArithmeticOption, TheArithmeticMarketData, CurrentSimParams);
    double AnalyticPrice = ExoticAnalyticPricer::PriceAnalyticSolution(TheArithmeticOption, TheArithmeticMarketData);

    REQUIRE(std::fabs(MCResults.Mean - AnalyticPrice) <= 2.58 * MCResults.StandardError + 0.02);
}

// OTM Call
TEST_CASE("ArithmeticAsian validation of ITM call MC price is within 2.58 (3 s.d.) * SE + 0.02 (abs buffer) of AnalyticSolutionArithmeticAsian", "[asian][arithmetic][validiation]")
{
    const auto TheArithmeticOption = ExoticOption::CreateArithmeticAsian(80.0, 1.0, 252, true);

    ExoticMCPricer::SimParams CurrentSimParams = TheArithmeticSimParams;
    CurrentSimParams.NumberOfDates = 252;

    const auto MCResults = ExoticMCPricer::PriceMCSimulation(TheArithmeticOption, TheArithmeticMarketData, CurrentSimParams);
    double AnalyticPrice = ExoticAnalyticPricer::PriceAnalyticSolution(TheArithmeticOption, TheArithmeticMarketData);

    REQUIRE(std::fabs(MCResults.Mean - AnalyticPrice) <= 2.58 * MCResults.StandardError + 0.02);
}

// ITM Call
TEST_CASE("ArithmeticAsian validation of OTM call MC price is within 2.58 (3 s.d.) * SE + 0.02 (abs buffer) of AnalyticSolutionArithmeticAsian", "[asian][arithmetic][validiation]")
{
    const auto TheArithmeticOption = ExoticOption::CreateArithmeticAsian(120.0, 1.0, 252, true);

    ExoticMCPricer::SimParams CurrentSimParams = TheArithmeticSimParams;
    CurrentSimParams.NumberOfDates = 252;

    const auto MCResults = ExoticMCPricer::PriceMCSimulation(TheArithmeticOption, TheArithmeticMarketData, CurrentSimParams);
    double AnalyticPrice = ExoticAnalyticPricer::PriceAnalyticSolution(TheArithmeticOption, TheArithmeticMarketData);

    REQUIRE(std::fabs(MCResults.Mean - AnalyticPrice) <= 2.58 * MCResults.StandardError + 0.02);
}

// ATM Put
TEST_CASE("ArithmeticAsian validation of ATM put MC price is within 2.58 (3 s.d.) * SE + 0.02 (abs buffer) of AnalyticSolutionArithmeticAsian", "[asian][arithmetic][validiation]")
{
    const auto TheArithmeticOption = ExoticOption::CreateArithmeticAsian(100.0, 1.0, 252, false);

    ExoticMCPricer::SimParams CurrentSimParams = TheArithmeticSimParams;
    CurrentSimParams.NumberOfDates = 252;

    const auto MCResults = ExoticMCPricer::PriceMCSimulation(TheArithmeticOption, TheArithmeticMarketData, CurrentSimParams);
    double AnalyticPrice = ExoticAnalyticPricer::PriceAnalyticSolution(TheArithmeticOption, TheArithmeticMarketData);

    REQUIRE(std::fabs(MCResults.Mean - AnalyticPrice) <= 2.58 * MCResults.StandardError + 0.02);
}

// ITM Put
TEST_CASE("ArithmeticAsian validation of ITM put MC price is within 2.58 (3 s.d.) * SE + 0.02 (abs buffer) of AnalyticSolutionArithmeticAsian", "[asian][arithmetic][validiation]")
{
    const auto TheArithmeticOption = ExoticOption::CreateArithmeticAsian(80.0, 1.0, 252, false);

    ExoticMCPricer::SimParams CurrentSimParams = TheArithmeticSimParams;
    CurrentSimParams.NumberOfDates = 252;

    const auto MCResults = ExoticMCPricer::PriceMCSimulation(TheArithmeticOption, TheArithmeticMarketData, CurrentSimParams);
    double AnalyticPrice = ExoticAnalyticPricer::PriceAnalyticSolution(TheArithmeticOption, TheArithmeticMarketData);

    REQUIRE(std::fabs(MCResults.Mean - AnalyticPrice) <= 2.58 * MCResults.StandardError + 0.02);
}

// OTM Put
TEST_CASE("ArithmeticAsian validation of OTM put MC price is within 2.58 (3 s.d.) * SE + 0.02 (abs buffer) of AnalyticSolutionArithmeticAsian", "[asian][arithmetic][validiation]")
{
    const auto TheArithmeticOption = ExoticOption::CreateArithmeticAsian(120.0, 1.0, 252, false);

    ExoticMCPricer::SimParams CurrentSimParams = TheArithmeticSimParams;
    CurrentSimParams.NumberOfDates = 252;

    const auto MCResults = ExoticMCPricer::PriceMCSimulation(TheArithmeticOption, TheArithmeticMarketData, CurrentSimParams);
    double AnalyticPrice = ExoticAnalyticPricer::PriceAnalyticSolution(TheArithmeticOption, TheArithmeticMarketData);

    REQUIRE(std::fabs(MCResults.Mean - AnalyticPrice) <= 2.58 * MCResults.StandardError + 0.02);
}
