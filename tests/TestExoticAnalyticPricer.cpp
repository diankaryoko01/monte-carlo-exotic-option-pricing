#define CATCH_CONFIG_MAIN
#include "../extern/catch2/catch.hpp"

#include "../Include/Apps/ExoticAnalyticPricer.hpp"
#include "../Include/Apps/ExoticOption.hpp"
#include "../Include/Products/AnalyticSolution/AnalyticSolutionArithmeticAsian.hpp"
#include "../Include/Products/AnalyticSolution/AnalyticSolutionGeometricAsian.hpp"
#include "../Include/Products/AnalyticSolution/AnalyticSolutionBarrier.hpp"
#include "../Include/Products/AnalyticSolution/AnalyticSolutionLookback.hpp"
#include "../Include/Utils/MarketData.hpp"

#include <cmath>
#include <stdexcept>

// Set MarketData parameters for repeated use across the tests
MarketData TheMarketData{
    TheMarketData.Spot = 100.0,
    TheMarketData.InterestRate = 0.1,
    TheMarketData.DividendYield = 0.03,
    TheMarketData.Volatility = 0.2};

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET A - Routing Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// ExoticAnalyticPricer  job is to inspect ExoticOption::ProductType and route pricing
// to the correct AnalyticSolution pricer.

TEST_CASE("ExoticAnalyticPricer routes ArithmeticAsian to the AnalyticSolutionArthimeticAsian pricer", "[app][analytic_pricer][routing]")
{
    const ExoticOption TheOption = ExoticOption::CreateArithmeticAsian(100.0, 1.0, 12, true);
    AnalyticSolutionArithmeticAsian DirectPricer;

    const double TheRoutedPrice = ExoticAnalyticPricer::PriceAnalyticSolution(TheOption, TheMarketData);
    const double TheDirectPrice = DirectPricer.PriceOption(TheOption, TheMarketData);

    REQUIRE(TheRoutedPrice == Approx(TheDirectPrice).epsilon(1e-12));
}

TEST_CASE("ExoticAnalyticPricer routes GeometricAsian to the ANalyticSolutionGeometricAsian pricer", "[app][analytic_pricer][routing]")
{
    const ExoticOption TheOption = ExoticOption::CreateGeometricAsian(100.0, 1.0, 12, false);
    AnalyticSolutionGeometricAsian DirectPricer;

    const double TheRoutedPrice = ExoticAnalyticPricer::PriceAnalyticSolution(TheOption, TheMarketData);

    const double TheDirectPrice = DirectPricer.PriceOption(TheOption, TheMarketData);

    REQUIRE(TheRoutedPrice == Approx(TheDirectPrice).epsilon(1e-12));
}

TEST_CASE("ExoticAnalyticPricer routes Barrier to the AnalyticSolutionBarrier pricer", "[app][analytic_pricer][routing]")
{
    const ExoticOption TheOption = ExoticOption::CreateBarrier(100.0, 1.0, 12, true, 80.0, 0.0);

    AnalyticSolutionBarrier DirectPricer;

    const double TheRoutedPrice = ExoticAnalyticPricer::PriceAnalyticSolution(TheOption, TheMarketData);
    const double TheDirectPrice = DirectPricer.PriceOption(TheOption, TheMarketData);

    REQUIRE(TheRoutedPrice == Approx(TheDirectPrice).epsilon(1e-12));
}

TEST_CASE("ExoticAnalyticPricer routes Lookback to the AnalyticSolutionLookback pricer", "[app][analytic_pricer][routing]")
{
    const ExoticOption TheOption = ExoticOption::CreateLookback(100.0, 1.0, 12, false);

    AnalyticSolutionLookback DirectPricer;

    const double TheRoutedPrice = ExoticAnalyticPricer::PriceAnalyticSolution(TheOption, TheMarketData);
    const double TheDirectPrice = DirectPricer.PriceOption(TheOption, TheMarketData);

    REQUIRE(TheRoutedPrice == Approx(TheDirectPrice).epsilon(1e-12));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET B - Sanity Check Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// These tests check that the ExoticAnalyticPricer returns sensible prices for all AnalyticSolution for
// Each option type. NOTE: this is already test individually in each of individual AnalyticSolution
// Unit test files but I have added it here for consistency.
//
//  Closed-form benchmark prices should be finite real numbers and should not be negative.

TEST_CASE("ExoticAnalyticPricer returns finite non-negative ArithmeticAsian price", "[app][analytic_pricer][sanity]")
{
    const ExoticOption TheOption = ExoticOption::CreateArithmeticAsian(100.0, 1.0, 12, true);

    const double TheAAPrice = ExoticAnalyticPricer::PriceAnalyticSolution(TheOption, TheMarketData);

    REQUIRE(std::isfinite(TheAAPrice));
    REQUIRE(TheAAPrice >= 0.0);
}

TEST_CASE("ExoticAnalyticPricer returns finite non-negative GeometricAsian price", "[app][analytic_pricer][sanity]")
{
    const ExoticOption TheOption = ExoticOption::CreateGeometricAsian(100.0, 1.0, 12, true);

    const double TheGAPrice = ExoticAnalyticPricer::PriceAnalyticSolution(TheOption, TheMarketData);

    REQUIRE(std::isfinite(TheGAPrice));
    REQUIRE(TheGAPrice >= 0.0);
}

TEST_CASE("ExoticAnalyticPricer returns finite non-negative Barrier price", "[app][analytic_pricer][sanity]")
{
    const ExoticOption TheOption = ExoticOption::CreateBarrier(100.0, 1.0, 12, true, 80.0, 0.0);

    const double TheBarrierPrice = ExoticAnalyticPricer::PriceAnalyticSolution(TheOption, TheMarketData);

    REQUIRE(std::isfinite(TheBarrierPrice));
    REQUIRE(TheBarrierPrice >= 0.0);
}

TEST_CASE("ExoticAnalyticPricer returns finite non-negative Lookback price", "[app][analytic_pricer][sanity]")
{
    const ExoticOption TheOption = ExoticOption::CreateLookback(100.0, 1.0, 12, true);

    const double TheLookbackPrice = ExoticAnalyticPricer::PriceAnalyticSolution(TheOption, TheMarketData);

    REQUIRE(std::isfinite(TheLookbackPrice));
    REQUIRE(TheLookbackPrice >= 0.0);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET C - Error Check Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// ExoticAnalyticPricer does not perform product-specific pricing itself.
// If the selected the AnalyticSolution pricer rejects invalid input, the wrapper
// should propagate that exception rather than swallowing it.

// Error should throw the case Spot < Barrier
TEST_CASE("ExoticAnalyticPricer propagates AnalyticSolutionBarrier spot-below-barrier errors", "[app][analytic_pricer][errors]")
{
    const ExoticOption TheOption = ExoticOption::CreateBarrier(100.0, 1.0, 12, true, 95.0, 0.0);

    REQUIRE_THROWS_AS(ExoticAnalyticPricer::PriceAnalyticSolution(TheOption, MarketData(94.0, 0.05, 0.00, 0.20)), std::invalid_argument);
}

// Error should throw if Strike < 0
TEST_CASE("ExoticAnalyticPricer propagates ANalyticSolutionLookback negative strike errors", "[app][analytic_pricer][errors]")
{
    const ExoticOption TheOption = ExoticOption::CreateLookback(-5.0, 1.0, 12, false);

    REQUIRE_THROWS_AS(ExoticAnalyticPricer::PriceAnalyticSolution(TheOption, MarketData(94.0, 0.05, 0.00, 0.20)), std::invalid_argument);
}

// Error should throw if Vol < 0
TEST_CASE("ExoticAnalyticPricer propagates AnalyticSolutionGeometricAsian negative vol errors", "[app][analytic_pricer][errors]")
{
    const ExoticOption TheOption = ExoticOption::CreateGeometricAsian(100.0, 1.0, 12, false);

    REQUIRE_THROWS_AS(ExoticAnalyticPricer::PriceAnalyticSolution(TheOption, MarketData(94.0, 0.05, 0.00, -0.20)), std::invalid_argument);
}
