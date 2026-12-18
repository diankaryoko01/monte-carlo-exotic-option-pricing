#define CATCH_CONFIG_MAIN
#define CATCH_CONFIG_ENABLE_BENCHMARKING
#include "catch.hpp"

#include "Utils/Parameters.hpp"
#include "Payoff/PayOff.hpp"
#include "Payoff/PayOffBridge.hpp"
#include "Products/PathDependentArithmeticAsian.hpp"
#include "Products/PathDependentGeometricAsian.hpp"
#include "Products/PathDependentBarrier.hpp"
#include "Products/PathDependentLookback.hpp"
#include "RNG/RandomMersenneTwister.hpp"
#include "RNG/RandomParkMiller.hpp"
#include "RNG/VarianceReduction/AntiThetic.hpp"
#include "RNG/VarianceReduction/Stratified.hpp"
#include "RNG/VarianceReduction/MomentMatching.hpp"
#include "Engines/ExoticBSEngine.hpp"
#include "Engines/ControlVariateEngine.hpp"
#include "Stats/StatisticsMeanVariance.hpp"
#include "Utils/Wrapper.hpp"

#include <vector>

// Use: ./tests/benchmark_exotic_options -r console "[benchmark]"

// STandard
//  S0 = 100,  K = 100,  r = 5%,  d = 0%,  σ = 20%,  T = 1 year
//  Barrier B = 120 (up-and-out),  Rebate = 0
//  12 monthly observation dates

static std::vector<double> make_look_at_times(unsigned int nDates, double expiry)
{
    std::vector<double> times(nDates);
    for (size_t i = 0; i < nDates; ++i)
        times[i] = (i + 1.0) * expiry / nDates;
    return times;
}



// TEST CASE 1: RNG : Mersenne Twister vs Park Miller
TEST_CASE("Benchmark RNG comparison", "[benchmark]")
{
    // market / model parameters
    ParametersConstant rParam(0.05);
    ParametersConstant dParam(0.00);
    ParametersConstant volParam(0.20);
    Parameters r(rParam), d(dParam), vol(volParam);

    double Spot   = 100.0;
    double Strike = 100.0;
    double Expiry = 1.0;

    unsigned int NumberOfDates = 12;
    unsigned int NumberOfPaths = 10000;

    auto lookAtTimes = make_look_at_times(NumberOfDates, Expiry);

    PayOffBridge thePayOff{PayOffPut(Strike)};
    Wrapper<PathDependent> theProduct(PathDependentArithmeticAsian(lookAtTimes, Expiry, thePayOff));

    // Mersenne Twister
    BENCHMARK("Mersenne Twister - Asian put 10k paths")
    {
        Wrapper<RandomBase> gen(RandomMersenneTwister(NumberOfDates, 1));
        ExoticBSEngine engine(theProduct, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, NumberOfPaths);
        return gatherer.GetResultsSoFar();
    };

    // Park Miller
    BENCHMARK("Park Miller - Asian put 10k paths")
    {
        Wrapper<RandomBase> gen(RandomParkMiller(NumberOfDates, 1));
        ExoticBSEngine engine(theProduct, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, NumberOfPaths);
        return gatherer.GetResultsSoFar();
    };
}



// TEST CASE 2: Antithetic variance reduction vs plain sampling

TEST_CASE("Benchmark AntiThetic vs plain sampling", "[benchmark]")
{
    ParametersConstant rParam(0.05);
    ParametersConstant dParam(0.00);
    ParametersConstant volParam(0.20);
    Parameters r(rParam), d(dParam), vol(volParam);

    double Spot   = 100.0;
    double Strike = 100.0;
    double Expiry = 1.0;

    unsigned int NumberOfDates = 12;
    unsigned int NumberOfPaths = 10000;

    auto lookAtTimes = make_look_at_times(NumberOfDates, Expiry);
    PayOffBridge thePayOff{PayOffPut(Strike)};
    Wrapper<PathDependent> theProduct(PathDependentArithmeticAsian(lookAtTimes, Expiry, thePayOff));

    // just Mersenne Twister
    BENCHMARK("Plain MT - Asian put 10k paths")
    {
        Wrapper<RandomBase> gen(RandomMersenneTwister(NumberOfDates, 1));
        ExoticBSEngine engine(theProduct, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, NumberOfPaths);
        return gatherer.GetResultsSoFar();
    };

    // AntiThetic wrapper with Mersenne Twister
    BENCHMARK("AntiThetic MT - Asian put 10k paths")
    {
        Wrapper<RandomBase> inner(RandomMersenneTwister(NumberOfDates, 1));
        Wrapper<RandomBase> gen((AntiThetic(inner)));
        ExoticBSEngine engine(theProduct, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, NumberOfPaths);
        return gatherer.GetResultsSoFar();
    };

    // just Park Miller
    BENCHMARK("Plain PM - Asian put 10k paths")
    {
        Wrapper<RandomBase> gen(RandomParkMiller(NumberOfDates, 1));
        ExoticBSEngine engine(theProduct, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, NumberOfPaths);
        return gatherer.GetResultsSoFar();
    };

    // AntiThetic wrapper with Park Miller
    BENCHMARK("AntiThetic PM - Asian put 10k paths")
    {
        Wrapper<RandomBase> inner(RandomParkMiller(NumberOfDates, 1));
        Wrapper<RandomBase> gen((AntiThetic(inner)));
        ExoticBSEngine engine(theProduct, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, NumberOfPaths);
        return gatherer.GetResultsSoFar();
    };
}



// TEST CASE 3: Option type comparison

TEST_CASE("Benchmark option type comparison", "[benchmark]")
{
    ParametersConstant rParam(0.05);
    ParametersConstant dParam(0.00);
    ParametersConstant volParam(0.20);
    Parameters r(rParam), d(dParam), vol(volParam);

    double Spot    = 100.0;
    double Strike  = 100.0;
    double Barrier = 120.0;
    double Rebate  = 0.0;
    double Expiry  = 1.0;

    unsigned int NumberOfDates = 12;
    unsigned int NumberOfPaths = 10000;

    auto lookAtTimes = make_look_at_times(NumberOfDates, Expiry);
    PayOffBridge callPayOff{PayOffCall(Strike)};
    PayOffBridge putPayOff{PayOffPut(Strike)};

    // Arithmetic Asian call
    BENCHMARK("Asian arithmetic call - 10k paths")
    {
        Wrapper<PathDependent> product(PathDependentArithmeticAsian(lookAtTimes, Expiry, callPayOff));
        Wrapper<RandomBase> gen(RandomMersenneTwister(NumberOfDates, 1));
        ExoticBSEngine engine(product, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, NumberOfPaths);
        return gatherer.GetResultsSoFar();
    };

    // Geometric Asian call
    BENCHMARK("Asian geometric call - 10k paths")
    {
        Wrapper<PathDependent> product(PathDependentGeometricAsian(lookAtTimes, Expiry, callPayOff));
        Wrapper<RandomBase> gen(RandomMersenneTwister(NumberOfDates, 1));
        ExoticBSEngine engine(product, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, NumberOfPaths);
        return gatherer.GetResultsSoFar();
    };

    // Barrier call (up-and-out)
    BENCHMARK("Barrier up-and-out call - 10k paths")
    {
        Wrapper<PathDependent> product(PathDependentBarrier(lookAtTimes, Expiry, callPayOff, Barrier, Rebate));
        Wrapper<RandomBase> gen(RandomMersenneTwister(NumberOfDates, 1));
        ExoticBSEngine engine(product, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, NumberOfPaths);
        return gatherer.GetResultsSoFar();
    };

    // Lookback call (uses max)
    BENCHMARK("Lookback call (max) - 10k paths")
    {
        Wrapper<PathDependent> product(PathDependentLookback(lookAtTimes, Expiry, callPayOff, false));
        Wrapper<RandomBase> gen(RandomMersenneTwister(NumberOfDates, 1));
        ExoticBSEngine engine(product, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, NumberOfPaths);
        return gatherer.GetResultsSoFar();
    };

    // Lookback put (uses min)
    BENCHMARK("Lookback put (min) - 10k paths")
    {
        Wrapper<PathDependent> product(PathDependentLookback(lookAtTimes, Expiry, putPayOff, true));
        Wrapper<RandomBase> gen(RandomMersenneTwister(NumberOfDates, 1));
        ExoticBSEngine engine(product, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, NumberOfPaths);
        return gatherer.GetResultsSoFar();
    };
}



// TEST CASE 4: Scaling with number of Monte Carlo paths

TEST_CASE("Benchmark scaling with number of paths", "[benchmark]")
{
    ParametersConstant rParam(0.05);
    ParametersConstant dParam(0.00);
    ParametersConstant volParam(0.20);
    Parameters r(rParam), d(dParam), vol(volParam);

    double Spot   = 100.0;
    double Strike = 100.0;
    double Expiry = 1.0;

    unsigned int NumberOfDates = 12;
    auto lookAtTimes = make_look_at_times(NumberOfDates, Expiry);
    PayOffBridge thePayOff{PayOffPut(Strike)};
    Wrapper<PathDependent> theProduct(PathDependentArithmeticAsian(lookAtTimes, Expiry, thePayOff));

    BENCHMARK("Asian put - MT - 1 000 paths")
    {
        Wrapper<RandomBase> gen(RandomMersenneTwister(NumberOfDates, 1));
        ExoticBSEngine engine(theProduct, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, 1000);
        return gatherer.GetResultsSoFar();
    };

    BENCHMARK("Asian put - MT - 5 000 paths")
    {
        Wrapper<RandomBase> gen(RandomMersenneTwister(NumberOfDates, 1));
        ExoticBSEngine engine(theProduct, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, 5000);
        return gatherer.GetResultsSoFar();
    };

    BENCHMARK("Asian put - MT - 10 000 paths")
    {
        Wrapper<RandomBase> gen(RandomMersenneTwister(NumberOfDates, 1));
        ExoticBSEngine engine(theProduct, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, 10000);
        return gatherer.GetResultsSoFar();
    };

    BENCHMARK("Asian put - MT - 50 000 paths")
    {
        Wrapper<RandomBase> gen(RandomMersenneTwister(NumberOfDates, 1));
        ExoticBSEngine engine(theProduct, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, 50000);
        return gatherer.GetResultsSoFar();
    };

    BENCHMARK("Asian put - MT - 100 000 paths")
    {
        Wrapper<RandomBase> gen(RandomMersenneTwister(NumberOfDates, 1));
        ExoticBSEngine engine(theProduct, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, 100000);
        return gatherer.GetResultsSoFar();
    };
}



// TEST CASE 5: Scaling with number of observation dates

TEST_CASE("Benchmark scaling with number of observation dates", "[benchmark]")
{
    ParametersConstant rParam(0.05);
    ParametersConstant dParam(0.00);
    ParametersConstant volParam(0.20);
    Parameters r(rParam), d(dParam), vol(volParam);

    double Spot   = 100.0;
    double Strike = 100.0;
    double Expiry = 1.0;

    unsigned int NumberOfPaths = 10000;
    PayOffBridge thePayOff{PayOffPut(Strike)};

    // quarterly (very discrete :3)
    BENCHMARK("Asian put - MT - 4 dates (quarterly)")
    {
        unsigned int nDates = 4;
        auto times = make_look_at_times(nDates, Expiry);
        Wrapper<PathDependent> product(PathDependentArithmeticAsian(times, Expiry, thePayOff));
        Wrapper<RandomBase> gen(RandomMersenneTwister(nDates, 1));
        ExoticBSEngine engine(product, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, NumberOfPaths);
        return gatherer.GetResultsSoFar();
    };

    // monthy
    BENCHMARK("Asian put - MT - 12 dates (monthly)")
    {
        unsigned int nDates = 12;
        auto times = make_look_at_times(nDates, Expiry);
        Wrapper<PathDependent> product(PathDependentArithmeticAsian(times, Expiry, thePayOff));
        Wrapper<RandomBase> gen(RandomMersenneTwister(nDates, 1));
        ExoticBSEngine engine(product, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, NumberOfPaths);
        return gatherer.GetResultsSoFar();
    };

    // weekly
    BENCHMARK("Asian put - MT - 52 dates (weekly)")
    {
        unsigned int nDates = 52;
        auto times = make_look_at_times(nDates, Expiry);
        Wrapper<PathDependent> product(PathDependentArithmeticAsian(times, Expiry, thePayOff));
        Wrapper<RandomBase> gen(RandomMersenneTwister(nDates, 1));
        ExoticBSEngine engine(product, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, NumberOfPaths);
        return gatherer.GetResultsSoFar();
    };

    // daily (252 trading dates convention)
    BENCHMARK("Asian put - MT - 252 dates (daily)")
    {
        unsigned int nDates = 252;
        auto times = make_look_at_times(nDates, Expiry);
        Wrapper<PathDependent> product(PathDependentArithmeticAsian(times, Expiry, thePayOff));
        Wrapper<RandomBase> gen(RandomMersenneTwister(nDates, 1));
        ExoticBSEngine engine(product, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, NumberOfPaths);
        return gatherer.GetResultsSoFar();
    };
}

// TEST CASE 6: Benchmark setup cost vs simulation cost
// To investigate whether setup is tiny compared to simulation (and in that case then the benchmark will show that most cost is in the simulation loop)

TEST_CASE("Benchmark engine setup versus simulation cost", "[benchmark]")
{
    ParametersConstant rParam(0.05);
    ParametersConstant dParam(0.00);
    ParametersConstant volParam(0.20);
    Parameters r(rParam), d(dParam), vol(volParam);

    double Spot   = 100.0;
    double Strike = 100.0;
    double Expiry = 1.0;

    unsigned int nDates = 252;
    unsigned int NumberOfPaths = 10000;

    auto times = make_look_at_times(nDates, Expiry);
    PayOffBridge thePayOff{PayOffPut(Strike)};
    Wrapper<PathDependent> product(PathDependentArithmeticAsian(times, Expiry, thePayOff));

    BENCHMARK("Engine setup only - 252 dates")
    {
        Wrapper<RandomBase> gen(RandomMersenneTwister(nDates, 1));
        ExoticBSEngine engine(product, r, d, vol, gen, Spot);
        return 0;
    };

    BENCHMARK("Engine setup + simulation - 252 dates, 10k paths")
    {
        Wrapper<RandomBase> gen(RandomMersenneTwister(nDates, 1));
        ExoticBSEngine engine(product, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, NumberOfPaths);
        return gatherer.GetResultsSoFar();
    };
}

// TEST CASE 7: Variance reduction comparison — ArithmeticAsian call
//
// Compares all five methods side by side on the same product and path count
// so you can read off SE values directly from the benchmark output.
//
// Methods:
//   Plain        — no variance reduction
//   AntiThetic   — RNG decorator, alternates +Z / -Z paths
//   Stratified   — stratified sampling across (0,1), Latin-hypercube style
//   MomentMatch  — forces sample mean = 0, sample variance = 1 per path vector
//   ControlVar   — geometric Asian analytical price as control variate

TEST_CASE("Benchmark VR comparison — ArithmeticAsian call", "[benchmark]")
{
    ParametersConstant rParam(0.05);
    ParametersConstant dParam(0.00);
    ParametersConstant volParam(0.20);
    Parameters r(rParam), d(dParam), vol(volParam);

    double Spot          = 100.0;
    double Strike        = 100.0;
    double Expiry        = 1.0;
    unsigned int  NDates = 12;
    unsigned long NPaths = 100000;

    auto times = make_look_at_times(NDates, Expiry);

    PayOffCall callPO(Strike);
    PayOffBridge payoff(callPO);

    PathDependentArithmeticAsian asianProduct(times, Expiry, payoff);
    Wrapper<PathDependent> wp(asianProduct);

    // Plain
    BENCHMARK("Asian call — Plain MC")
    {
        Wrapper<RandomBase> gen(RandomMersenneTwister(NDates, 1));
        ExoticBSEngine engine(wp, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, NPaths);
        return gatherer.GetResultsSoFar();
    };

    // AntiThetic
    BENCHMARK("Asian call — AntiThetic")
    {
        Wrapper<RandomBase> inner(RandomMersenneTwister(NDates, 1));
        Wrapper<RandomBase> gen((AntiThetic(inner)));
        ExoticBSEngine engine(wp, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, NPaths);
        return gatherer.GetResultsSoFar();
    };

    // Stratified
    BENCHMARK("Asian call — Stratified")
    {
        Wrapper<RandomBase> gen(StratifiedSampling(NDates, NPaths, 1));
        ExoticBSEngine engine(wp, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, NPaths);
        return gatherer.GetResultsSoFar();
    };

    // Moment Matching (cross-path batch mode: BatchSize = NPaths)
    BENCHMARK("Asian call — MomentMatching")
    {
        Wrapper<RandomBase> inner(new RandomMersenneTwister(NDates, 1));
        Wrapper<RandomBase> gen(new MomentMatching(inner, NPaths));
        ExoticBSEngine engine(wp, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, NPaths);
        return gatherer.GetResultsSoFar();
    };

    // Control Variate (auto-detects geometric Asian analytical price as CV)
    BENCHMARK("Asian call — ControlVariate")
    {
        Wrapper<RandomBase> gen(RandomMersenneTwister(NDates, 1));
        ControlVariateEngine engine(wp, r, d, vol, gen, Spot, Strike, Expiry, true);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, NPaths);
        return gatherer.GetResultsSoFar();
    };
}



// TEST CASE 8: Variance reduction comparison — Barrier call (down-and-out)
//
// Same five methods applied to a down-and-out barrier call.
// ControlVariateEngine falls back to vanilla European as the CV here.

TEST_CASE("Benchmark VR comparison — Barrier call (down-and-out)", "[benchmark]")
{
    ParametersConstant rParam(0.05);
    ParametersConstant dParam(0.00);
    ParametersConstant volParam(0.20);
    Parameters r(rParam), d(dParam), vol(volParam);

    double Spot          = 100.0;
    double Strike        = 100.0;
    double BarrierLevel  = 85.0;
    double Rebate        = 0.0;
    double Expiry        = 1.0;
    unsigned int  NDates = 12;
    unsigned long NPaths = 100000;

    auto times = make_look_at_times(NDates, Expiry);

    PayOffCall callPO(Strike);
    PayOffBridge payoff(callPO);

    PathDependentBarrier barrierProduct(times, Expiry, payoff, BarrierLevel, Rebate);
    Wrapper<PathDependent> wp(barrierProduct);

    // Plain
    BENCHMARK("Barrier call — Plain MC")
    {
        Wrapper<RandomBase> gen(RandomMersenneTwister(NDates, 1));
        ExoticBSEngine engine(wp, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, NPaths);
        return gatherer.GetResultsSoFar();
    };

    // AntiThetic
    BENCHMARK("Barrier call — AntiThetic")
    {
        Wrapper<RandomBase> inner(RandomMersenneTwister(NDates, 1));
        Wrapper<RandomBase> gen((AntiThetic(inner)));
        ExoticBSEngine engine(wp, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, NPaths);
        return gatherer.GetResultsSoFar();
    };

    // Stratified
    BENCHMARK("Barrier call — Stratified")
    {
        Wrapper<RandomBase> gen(StratifiedSampling(NDates, NPaths, 1));
        ExoticBSEngine engine(wp, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, NPaths);
        return gatherer.GetResultsSoFar();
    };

    // Moment Matching (cross-path batch mode: BatchSize = NPaths)
    BENCHMARK("Barrier call — MomentMatching")
    {
        Wrapper<RandomBase> inner(new RandomMersenneTwister(NDates, 1));
        Wrapper<RandomBase> gen(new MomentMatching(inner, NPaths));
        ExoticBSEngine engine(wp, r, d, vol, gen, Spot);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, NPaths);
        return gatherer.GetResultsSoFar();
    };

    // Control Variate (vanilla European as CV for barrier)
    BENCHMARK("Barrier call — ControlVariate")
    {
        Wrapper<RandomBase> gen(RandomMersenneTwister(NDates, 1));
        ControlVariateEngine engine(wp, r, d, vol, gen, Spot, Strike, Expiry, true);
        StatisticsMeanVariance gatherer;
        engine.DoSimulation(gatherer, NPaths);
        return gatherer.GetResultsSoFar();
    };
}
