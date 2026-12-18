#define CATCH_CONFIG_MAIN
#include "catch.hpp"

#if 0

#include "../../Include/Utils/Parameters.hpp"
#include "../../Include/Apps/ExoticOption.hpp"
#include "../../Include/Engines/ExoticBSEngine.hpp"
#include "../../Include/Products/PathDependentAsian.hpp"
#include "../../Include/Payoff/PayOffBridge.hpp"
#include "../../Include/Payoff/PayOff.hpp"
#include "../../Include/RNG/RandomMersenneTwister.hpp"
#include "../../Include/Stats/StatisticsMeanVariance.hpp"
#include "../../Include/Utils/Wrapper.hpp"

#include <cmath>
#include <vector>

namespace
{
    constexpr double spot = 100.0;
    constexpr double strike = 100.0;
    constexpr double rate = 0.05;
    constexpr double dividend = 0.0;
    constexpr double vol = 0.20;
    constexpr double expiry = 1.0;

    constexpr unsigned long numberOfPaths = 200000;
    constexpr int generatorType = 1;
    constexpr int engineType = 1;

    constexpr double EPSILON = 1e-8;

    double NormalCDF(double x)
    {
        return 0.5 * std::erfc(-x / std::sqrt(2.0));
    }

    double BlackScholesCallPrice(
        double spot,
        double strike,
        double rate,
        double dividend,
        double vol,
        double expiry)
    {
        const double sqrtT = std::sqrt(expiry);
        const double d1 = (std::log(spot / strike) + (rate - dividend + 0.5 * vol * vol) * expiry) / (vol * sqrtT);
        const double d2 = d1 - vol * sqrtT;
        const double call_price = spot * std::exp(-dividend * expiry) * NormalCDF(d1) - strike * std::exp(-rate * expiry) * NormalCDF(d2);
        return call_price;
    }

    double PriceOption(const Wrapper<PathDependent> &option, unsigned int numberOfDates)
    {
        std::vector<std::vector<double>> results = ExoticPricer::Price(
            option,
            spot,
            rate,
            dividend,
            vol,
            numberOfDates,
            numberOfPaths,
            generatorType,
            engineType);

        REQUIRE_FALSE(results.empty());
        REQUIRE(results[0].size() >= 1);

        return results[0][0];
    }

    double PriceOptionStandardError(const Wrapper<PathDependent> &option,
                                    unsigned int numberOfDates,
                                    unsigned long paths)
    {
        std::vector<std::vector<double>> results = ExoticPricer::Price(
            option,
            spot,
            rate,
            dividend,
            vol,
            numberOfDates,
            paths,
            generatorType,
            engineType);

        REQUIRE_FALSE(results.empty());
        REQUIRE(results[0].size() >= 4);

        return results[0][3];
    }

    Wrapper<PathDependent> CreateVanillaCall()
    {
        const bool isCall = true;
        const bool useGeometric = false;

        ExoticOption vanillaInput = ExoticOption::CreateAsian(strike, expiry, 1, isCall, useGeometric);

        return vanillaInput.CreateProduct();
    }
}

// Tests for Parameters
TEST_CASE("Constant parameter returns correct integral mean and RMS", "[tests]")
{
    const double c = 0.25;
    ParametersConstant inner_param(c);
    Parameters param(inner_param);

    const double t1 = 1.0;
    const double t2 = 3.0;

    REQUIRE(param.Integral(t1, t2) == Approx(0.5));
    REQUIRE(param.IntegralSquare(t1, t2) == Approx(0.125));
    REQUIRE(param.Mean(t1, t2) == Approx(0.25));
    REQUIRE(param.RootMeanSquare(t1, t2) == Approx(0.25));
}

TEST_CASE("Zero constant parameter returns zero quantities", "[tests]")
{
    ParametersConstant inner_param(0.0);
    Parameters param(inner_param);

    const double t1 = 2.0;
    const double t2 = 5.0;

    REQUIRE(param.Integral(t1, t2) == Approx(0.0));
    REQUIRE(param.IntegralSquare(t1, t2) == Approx(0.0));
    REQUIRE(param.Mean(t1, t2) == Approx(0.0));
    REQUIRE(param.RootMeanSquare(t1, t2) == Approx(0.0));
}

// Tests for ExoticOption and ExoticPricer
TEST_CASE("MC price for one-fixing Asian call is close to Black-Scholes call", "[engine][mc]")
{
    Wrapper<PathDependent> vanillaOption = CreateVanillaCall();

    const double mcPrice = PriceOption(vanillaOption, 1);
    const double bsPrice = BlackScholesCallPrice(spot, strike, rate, dividend, vol, expiry);

    REQUIRE(mcPrice == Approx(bsPrice).margin(0.10));
}

TEST_CASE("Barrier call is worth no more than vanilla call", "[engine][barrier]")
{
    const bool isCall = true;
    const unsigned int barrierDates = 50;
    const double barrier = 90.0;
    const double rebate = 0.0;

    Wrapper<PathDependent> vanillaOption = CreateVanillaCall();

    ExoticOption barrierInput = ExoticOption::CreateBarrier(strike, expiry, barrierDates, isCall, barrier, rebate);
    Wrapper<PathDependent> barrierOption = barrierInput.CreateProduct();

    const double vanillaPrice = PriceOption(vanillaOption, 1);
    const double barrierPrice = PriceOption(barrierOption, barrierDates);

    REQUIRE(barrierPrice <= vanillaPrice + EPSILON);
}

TEST_CASE("Lookback call is worth at least as much as vanilla call", "[engine][lookback]")
{
    const bool isCall = true;
    const unsigned int lookbackDates = 50;

    Wrapper<PathDependent> vanillaOption = CreateVanillaCall();

    ExoticOption lookbackInput = ExoticOption::CreateLookback(strike, expiry, lookbackDates, isCall);
    Wrapper<PathDependent> lookbackOption = lookbackInput.CreateProduct();

    const double vanillaPrice = PriceOption(vanillaOption, 1);
    const double lookbackPrice = PriceOption(lookbackOption, lookbackDates);

    REQUIRE(lookbackPrice >= vanillaPrice - EPSILON);
}

TEST_CASE("Lookback call under zero volatility matches deterministic payoff", "[engine][lookback]")
{
    const bool isCall = true;
    const unsigned int lookbackDates = 50;

    ExoticOption lookbackInput = ExoticOption::CreateLookback(strike, expiry, lookbackDates, isCall);
    Wrapper<PathDependent> lookbackOption = lookbackInput.CreateProduct();

    const double zeroVol = 0.0;

    std::vector<std::vector<double>> results = ExoticPricer::Price(
        lookbackOption,
        spot,
        rate,
        dividend,
        zeroVol,
        lookbackDates,
        numberOfPaths,
        generatorType,
        engineType);

    REQUIRE_FALSE(results.empty());
    REQUIRE(results[0].size() >= 1);

    const double lookbackPrice = results[0][0];

    const double ST = spot * std::exp((rate - dividend) * expiry);
    const double expectedPrice = std::exp(-rate * expiry) * std::max(ST - strike, 0.0);

    REQUIRE(lookbackPrice == Approx(expectedPrice).margin(1e-6));
}

TEST_CASE("Lookback call with more monitoring dates is worth at least as much as with fewer monitoring dates", "[engine][lookback]")
{
    const bool isCall = true;

    const unsigned int fewDates = 10;
    const unsigned int manyDates = 50;

    ExoticOption lookbackFewDates = ExoticOption::CreateLookback(strike, expiry, fewDates, isCall);
    Wrapper<PathDependent> lookbackFew = lookbackFewDates.CreateProduct();

    ExoticOption lookbackManyDates = ExoticOption::CreateLookback(strike, expiry, manyDates, isCall);
    Wrapper<PathDependent> lookbackMany = lookbackManyDates.CreateProduct();

    const double priceFewDates = PriceOption(lookbackFew, fewDates);
    const double priceManyDates = PriceOption(lookbackMany, manyDates);

    REQUIRE(priceManyDates >= priceFewDates - EPSILON);
}

TEST_CASE("More paths reduce Monte Carlo standard error", "[engine][mc]")
{
    Wrapper<PathDependent> vanillaOption = CreateVanillaCall();

    const double seFew = PriceOptionStandardError(vanillaOption, 1, 10000);
    const double seMany = PriceOptionStandardError(vanillaOption, 1, 100000);

    REQUIRE(seMany < seFew);
}

// Tests for ExoticEngine and ExoticBSEngine
TEST_CASE("ExoticBSEngine prices one-fixing Asian call close to Black-Scholes", "[engine][direct]")
{
    std::vector<double> lookAtTimes{expiry};

    PayOffCall callPayoff(strike);
    PayOffBridge payoff(callPayoff);

    PathDependentAsian asianOption(lookAtTimes, expiry, payoff, false);

    ParametersConstant rInner(rate);
    Parameters rParam(rInner);

    ParametersConstant dInner(dividend);
    Parameters dParam(dInner);

    ParametersConstant volInner(vol);
    Parameters volParam(volInner);

    RandomMersenneTwister rng(1);
    StatisticsMeanVariance gatherer;

    ExoticBSEngine engine(asianOption, rParam, dParam, volParam, rng, spot);
    engine.DoSimulation(gatherer, numberOfPaths);

    std::vector<std::vector<double>> results = gatherer.GetResultsSoFar();

    REQUIRE_FALSE(results.empty());
    REQUIRE(results[0].size() >= 1);

    const double mcPrice = results[0][0];
    const double bsPrice = BlackScholesCallPrice(
        spot, strike, rate, dividend, vol, expiry);

    REQUIRE(mcPrice == Approx(bsPrice).margin(0.10));
}

#endif