#define CATCH_CONFIG_MAIN
#include "../extern/catch2/catch.hpp"

#include "../Include/Apps/ExoticMCPricer.hpp"
#include "../Include/Apps/ExoticOption.hpp"
#include "../Include/Apps/ExoticAnalyticPricer.hpp"
#include "../Include/Utils/MarketData.hpp"

#include <cmath>
#include <vector>

// Baseline Monte Carlo settings used across thetests
ExoticMCPricer::SimParams SimParams()
{
    ExoticMCPricer::SimParams TheSimParams{};
    TheSimParams.NumberOfDates = 4;
    TheSimParams.NumberOfPaths = 32;
    TheSimParams.GeneratorType = ExoticMCPricer::RandomGeneratorType::MersenneTwister;
    TheSimParams.VRType = ExoticMCPricer::VarianceReductionType::None;
    TheSimParams.EngineType = ExoticMCPricer::PricingEngineType::ExoticBS;
    TheSimParams.StratifiedNumberOfStrata = 8;
    TheSimParams.StratifiedDimensionality = 4;
    TheSimParams.ControlVariateCoeff = 1.0;
    return TheSimParams;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET A - Result Sanity Check and Structural Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// These tests check that the returned summary statistics are valid and internally
// consistent.

TEST_CASE("ExoticMCPricer returns valid summary statistics", "[app][mc_pricer][sanity]")
{
    const ExoticOption TheOption = ExoticOption::CreateArithmeticAsian(100.0, 1.0, 4, true);
    const MarketData TheMarketData(100.0, 0.05, 0.00, 0.20);
    const auto TheSimParams = SimParams();

    const auto TheMCResults = ExoticMCPricer::PriceMCSimulation(TheOption, TheMarketData, TheSimParams);

    REQUIRE(std::isfinite(TheMCResults.Mean));
    REQUIRE(std::isfinite(TheMCResults.Variance));
    REQUIRE(std::isfinite(TheMCResults.StandardDeviation));
    REQUIRE(std::isfinite(TheMCResults.StandardError));

    REQUIRE(TheMCResults.Variance >= 0.0);
    REQUIRE(TheMCResults.StandardDeviation >= 0.0);
    REQUIRE(TheMCResults.StandardError >= 0.0);

    REQUIRE(TheMCResults.ConfidenceIntervalLower <= TheMCResults.Mean);
    REQUIRE(TheMCResults.Mean <= TheMCResults.ConfidenceIntervalUpper);

    REQUIRE(TheMCResults.Min <= TheMCResults.Max);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET B - Reproducibility Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// With a fixed generator construction, repeated Monte Carlo calls using the same
// settings should reproduce the same outputs.

// Test for GeometricAsian and MersenneTwister
TEST_CASE("ExoticMCPricer is reproducible with Mersenne Twister", "[app][mc_pricer][reproducibility]")
{
    const ExoticOption TheOption = ExoticOption::CreateGeometricAsian(100.0, 1.0, 4, true);
    const MarketData TheMarketData(100.0, 0.05, 0.00, 0.20);

    auto TheSimParams = SimParams();

    const auto FirstGeometricAsianResults = ExoticMCPricer::PriceMCSimulation(TheOption, TheMarketData, TheSimParams);
    const auto SecondGeometricAsianResults = ExoticMCPricer::PriceMCSimulation(TheOption, TheMarketData, TheSimParams);

    REQUIRE(FirstGeometricAsianResults.Mean == Approx(SecondGeometricAsianResults.Mean).epsilon(1e-12));
    REQUIRE(FirstGeometricAsianResults.Variance == Approx(SecondGeometricAsianResults.Variance).epsilon(1e-12));
}

// Test for Lookback and ParkerMiller
TEST_CASE("ExoticMCPricer is reproducible with Park Miller", "[app][mc_pricer][reproducibility]")
{
    const ExoticOption TheOption = ExoticOption::CreateLookback(120.0, 1.5, 4, true);
    const MarketData TheMarketData(100.0, 0.1, 0.00, 0.15);

    auto TheSimParams = SimParams();
    TheSimParams.GeneratorType = ExoticMCPricer::RandomGeneratorType::ParkMiller;

    const auto FirstLookbackResults = ExoticMCPricer::PriceMCSimulation(TheOption, TheMarketData, TheSimParams);
    const auto SecondLookbackResults = ExoticMCPricer::PriceMCSimulation(TheOption, TheMarketData, TheSimParams);

    REQUIRE(FirstLookbackResults.Mean == Approx(SecondLookbackResults.Mean).epsilon(1e-12));
    REQUIRE(FirstLookbackResults.Variance == Approx(SecondLookbackResults.Variance).epsilon(1e-12));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET C - Benchmark Comparison Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// The MCPricer should be consistent with the AnalyticSolution benchmarks.

TEST_CASE("ExoticMCPricer GeometricAsian price is close to AnalyticSolutionGeometricAsian benchmark", "[app][mc_pricer][benchmark]")
{
    const ExoticOption TheOption = ExoticOption::CreateGeometricAsian(100.0, 1.0, 12, true);
    const MarketData TheMarketData(100.0, 0.05, 0.00, 0.20);

    auto TheSimParams = SimParams();
    TheSimParams.NumberOfDates = 12;
    TheSimParams.NumberOfPaths = 10000;

    const auto TheMCResults =
        ExoticMCPricer::PriceMCSimulation(TheOption, TheMarketData, TheSimParams);

    const double TheBenchmarkPrice = ExoticAnalyticPricer::PriceAnalyticSolution(TheOption, TheMarketData);

    REQUIRE(std::fabs(TheMCResults.Mean - TheBenchmarkPrice) <= 3.0 * TheMCResults.StandardError);
}

TEST_CASE("ExoticMCPricer Barrier price is close to AnalyticSolutionBarrier benchmark", "[app][mc_pricer][benchmark]")
{
    const ExoticOption TheOption = ExoticOption::CreateBarrier(100.0, 3.0, 52, false, 80, 3.0);
    const MarketData TheMarketData(100.0, 0.07, 0.03, 0.10);

    auto TheSimParams = SimParams();
    TheSimParams.NumberOfDates = 52;
    TheSimParams.NumberOfPaths = 10000;

    const auto TheMCResults =
        ExoticMCPricer::PriceMCSimulation(TheOption, TheMarketData, TheSimParams);

    const double TheBenchmarkPrice = ExoticAnalyticPricer::PriceAnalyticSolution(TheOption, TheMarketData);

    REQUIRE(std::fabs(TheMCResults.Mean - TheBenchmarkPrice) <= 3.0 * TheMCResults.StandardError);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET D - Error throw check Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// These tests check that ExoticMCPricer rejects invalid enum selections.

TEST_CASE("ExoticMCPricer throws on invalid generator type", "[app][mc_pricer][errors]")
{
    const ExoticOption TheOption = ExoticOption::CreateArithmeticAsian(100.0, 1.0, 4, true);
    const MarketData TheMarketData(100.0, 0.05, 0.00, 0.20);

    auto TheSimParams = SimParams();
    TheSimParams.GeneratorType = static_cast<ExoticMCPricer::RandomGeneratorType>(123);

    REQUIRE_THROWS_AS(ExoticMCPricer::PriceMCSimulation(TheOption, TheMarketData, TheSimParams), std::runtime_error);
}

TEST_CASE("ExoticMCPricer throws on invalid engine type", "[app][mc_pricer][errors]")
{
    const ExoticOption TheOption = ExoticOption::CreateArithmeticAsian(100.0, 1.0, 4, true);
    const MarketData TheMarketData(100.0, 0.05, 0.00, 0.20);

    auto TheSimParams = SimParams();
    TheSimParams.EngineType = static_cast<ExoticMCPricer::PricingEngineType>(123);

    REQUIRE_THROWS_AS(ExoticMCPricer::PriceMCSimulation(TheOption, TheMarketData, TheSimParams), std::runtime_error);
}
