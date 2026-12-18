#define CATCH_CONFIG_MAIN
#include "catch.hpp"

#include "Utils/Parameters.hpp"
#include "Payoff/PayOff.hpp"
#include "Payoff/PayOffBridge.hpp"
#include "Products/PathDependentArithmeticAsian.hpp"
#include "Products/PathDependentBarrier.hpp"
#include "Engines/ExoticBSEngine.hpp"
#include "Engines/ControlVariateEngine.hpp"
#include "RNG/RandomMersenneTwister.hpp"
#include "Stats/StatisticsMeanVariance.hpp"
#include "Utils/Wrapper.hpp"

#include <vector>
#include <cmath>

namespace
{
    const double Spot   = 100.0;
    const double Strike = 100.0;
    const double Rate   = 0.05;
    const double Div    = 0.00;
    const double Vol    = 0.20;
    const double Expiry = 1.0;

    std::vector<double> makeTimes(unsigned int n, double T)
    {
        std::vector<double> t(n);
        for (unsigned int i = 0; i < n; ++i)
            t[i] = (i + 1.0) * T / n;
        return t;
    }

    Parameters makeParam(double v)
    {
        ParametersConstant c(v);
        return Parameters(c);
    }
}

// TEST 1: ControlVariateEngine constructs for ArithmeticAsian
TEST_CASE("ControlVariateEngine constructs for ArithmeticAsian", "[cv]")
{
    auto times = makeTimes(12, Expiry);
    PayOffCall callPayOff(Strike);
    PayOffBridge payoff(callPayOff);
    PathDependentArithmeticAsian product(times, Expiry, payoff);
    Wrapper<PathDependent> wp(product);

    Wrapper<RandomBase> gen(RandomMersenneTwister(12, 1));

    REQUIRE_NOTHROW(
        ControlVariateEngine(wp, makeParam(Rate), makeParam(Div),
                             makeParam(Vol), gen, Spot, Strike, Expiry, true)
    );
}


// TEST 2: ControlVariateEngine constructs for Barrier option
TEST_CASE("ControlVariateEngine constructs for Barrier option", "[cv]")
{
    auto times = makeTimes(12, Expiry);
    PayOffCall callPayOff(Strike);
    PayOffBridge payoff(callPayOff);
    PathDependentBarrier product(times, Expiry, payoff, 85.0, 0.0);
    Wrapper<PathDependent> wp(product);

    Wrapper<RandomBase> gen(RandomMersenneTwister(12, 1));

    REQUIRE_NOTHROW(
        ControlVariateEngine(wp, makeParam(Rate), makeParam(Div),
                             makeParam(Vol), gen, Spot, Strike, Expiry, true)
    );
}


// TEST 3: DoSimulation produces positive price for ArithmeticAsian
TEST_CASE("ControlVariateEngine DoSimulation produces positive price for ArithmeticAsian", "[cv]")
{
    auto times = makeTimes(12, Expiry);
    PayOffCall callPayOff(Strike);
    PayOffBridge payoff(callPayOff);
    PathDependentArithmeticAsian product(times, Expiry, payoff);
    Wrapper<PathDependent> wp(product);

    Wrapper<RandomBase> gen(RandomMersenneTwister(12, 1));
    ControlVariateEngine engine(wp, makeParam(Rate), makeParam(Div),
                                makeParam(Vol), gen, Spot, Strike, Expiry, true);

    StatisticsMeanVariance gatherer;
    REQUIRE_NOTHROW(engine.DoSimulation(gatherer, 50000));

    auto results = gatherer.GetResultsSoFar();
    double mean = results[0][0];

    REQUIRE(mean > 0.0);
}


// TEST 4: DoSimulation produces positive price for Barrier option
TEST_CASE("ControlVariateEngine DoSimulation produces positive price for Barrier option", "[cv]")
{
    auto times = makeTimes(12, Expiry);
    PayOffCall callPayOff(Strike);
    PayOffBridge payoff(callPayOff);
    PathDependentBarrier product(times, Expiry, payoff, 85.0, 0.0);
    Wrapper<PathDependent> wp(product);

    Wrapper<RandomBase> gen(RandomMersenneTwister(12, 1));
    ControlVariateEngine engine(wp, makeParam(Rate), makeParam(Div),
                                makeParam(Vol), gen, Spot, Strike, Expiry, true);

    StatisticsMeanVariance gatherer;
    REQUIRE_NOTHROW(engine.DoSimulation(gatherer, 50000));

    auto results = gatherer.GetResultsSoFar();
    double mean = results[0][0];

    REQUIRE(mean > 0.0);
}

// TEST 5: SE of ControlVariateEngine is lower than plain MC for ArithmeticAsian
TEST_CASE("ControlVariateEngine SE is lower than plain MC SE for ArithmeticAsian", "[cv]")
{
    auto times = makeTimes(12, Expiry);
    PayOffCall callPayOff(Strike);
    PayOffBridge payoff(callPayOff);
    PathDependentArithmeticAsian product(times, Expiry, payoff);
    Wrapper<PathDependent> wp(product);

    const unsigned long nPaths = 100000;

    // Plain MC
    Wrapper<RandomBase> gen1(RandomMersenneTwister(12, 1));
    ExoticBSEngine plainEngine(wp, makeParam(Rate), makeParam(Div),
                               makeParam(Vol), gen1, Spot);
    StatisticsMeanVariance g1;
    plainEngine.DoSimulation(g1, nPaths);
    double plainSE = g1.GetResultsSoFar()[0][3];  // index 3 = standard error

    // CV MC
    Wrapper<RandomBase> gen2(RandomMersenneTwister(12, 2));
    ControlVariateEngine cvEngine(wp, makeParam(Rate), makeParam(Div),
                                  makeParam(Vol), gen2, Spot, Strike, Expiry, true);
    StatisticsMeanVariance g2;
    cvEngine.DoSimulation(g2, nPaths);
    double cvSE = g2.GetResultsSoFar()[0][3];

    REQUIRE(cvSE < plainSE);
}