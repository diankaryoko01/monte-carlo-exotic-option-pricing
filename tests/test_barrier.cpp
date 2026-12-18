#define CATCH_CONFIG_MAIN
#include "catch.hpp"

#include "PathDependentBarrier.hpp"
#include "PayOffBridge.hpp"
#include "CashFlow.hpp"
#include "PayOff.hpp"

#include <vector>

#define EPSILON 1e-14

// test that MaxNumberOfCashFlows() returns 1
TEST_CASE("MaxNumberOfCashFlows returns 1", "[PathDependentBarrier]")
{
    std::vector<double> lookAtTimes{0.25, 0.5, 0.75};
    double deliveryTime = 1.0;

    PayOffCall callPayOff(100.0);
    PayOffBridge payoff(callPayOff);

    PathDependentBarrier product(
        lookAtTimes,
        deliveryTime,
        payoff,
        90.0,
        5.0
    );

    REQUIRE(product.MaxNumberOfCashFlows() == 1);
}

// test that PossibleCashFlowTimes() returns (monitoring times + delivery time)
TEST_CASE("PossibleCashFlowTimes returns monitoring times plus delivery time", "[PathDependentBarrier]")
{
    std::vector<double> lookAtTimes{0.25, 0.5, 0.75};
    double deliveryTime = 1.0;

    PayOffCall callPayOff(100.0);
    PayOffBridge payoff(callPayOff);

    PathDependentBarrier product(
        lookAtTimes,
        deliveryTime,
        payoff,
        90.0,
        5.0
    );

    std::vector<double> times = product.PossibleCashFlowTimes();

    REQUIRE(times.size() == 4);
    REQUIRE(times[0] == Approx(0.25).epsilon(EPSILON));
    REQUIRE(times[1] == Approx(0.5).epsilon(EPSILON));
    REQUIRE(times[2] == Approx(0.75).epsilon(EPSILON));
    REQUIRE(times[3] == Approx(1.0).epsilon(EPSILON));
}

// test case(barrier is never hit) -> payoff at delivery
TEST_CASE("CashFlows returns terminal payoff when barrier is not hit", "[PathDependentBarrier]")
{
    std::vector<double> lookAtTimes{0.25, 0.5, 0.75};
    double deliveryTime = 1.0;

    PayOffCall callPayOff(100.0);
    PayOffBridge payoff(callPayOff);

    PathDependentBarrier product(
        lookAtTimes,
        deliveryTime,
        payoff,
        90.0,
        5.0
    );

    std::vector<double> spotValues{110.0, 120.0, 130.0};
    std::vector<CashFlow> flows(2);

    unsigned int numberFlows = product.CashFlows(spotValues, flows);

    REQUIRE(numberFlows == 1);
    REQUIRE(flows[0].TimeIndex == 3);
    REQUIRE(flows[0].Amount == Approx(30.0).epsilon(EPSILON));
}

// test case (barrier is hit) -> rebate paid
TEST_CASE("CashFlows returns rebate when barrier is hit", "[PathDependentBarrier]")
{
    std::vector<double> lookAtTimes{0.25, 0.5, 0.75};
    double deliveryTime = 1.0;

    PayOffCall callPayOff(100.0);
    PayOffBridge payoff(callPayOff);

    PathDependentBarrier product(
        lookAtTimes,
        deliveryTime,
        payoff,
        90.0,
        5.0
    );

    std::vector<double> spotValues{110.0, 85.0, 130.0};
    std::vector<CashFlow> flows(2);

    unsigned int numberFlows = product.CashFlows(spotValues, flows);

    REQUIRE(numberFlows == 1);
    REQUIRE(flows[0].TimeIndex == 1);
    REQUIRE(flows[0].Amount == Approx(5.0).epsilon(EPSILON));
}