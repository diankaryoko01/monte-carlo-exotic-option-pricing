#define CATCH_CONFIG_MAIN
#include "catch.hpp"

#include "PathDependentLookback.hpp"
#include "PayOffBridge.hpp"
#include "CashFlow.hpp"
#include "PayOff.hpp"

#include <vector>

#define EPSILON 1e-14

// test that MaxNumberOfCashFlows() returns 1
TEST_CASE("MaxNumberOfCashFlows returns 1", "[PathDependentLookback]")
{
    std::vector<double> lookAtTimes{0.25, 0.5, 0.75};
    double deliveryTime = 1.0;

    PayOffPut putPayOff(100.0);
    PayOffBridge payoff(putPayOff);

    PathDependentLookback product(
        lookAtTimes,
        deliveryTime,
        payoff,
        true
    );

    REQUIRE(product.MaxNumberOfCashFlows() == 1);
}

// test that PossibleCashFlowTimes() returns the delivery time
TEST_CASE("PossibleCashFlowTimes returns delivery time only", "[PathDependentLookback]")
{
    std::vector<double> lookAtTimes{0.25, 0.5, 0.75};
    double deliveryTime = 1.0;

    PayOffPut putPayOff(100.0);
    PayOffBridge payoff(putPayOff);

    PathDependentLookback product(
        lookAtTimes,
        deliveryTime,
        payoff,
        true
    );

    std::vector<double> times = product.PossibleCashFlowTimes();

    REQUIRE(times.size() == 1);
    REQUIRE(times[0] == Approx(1.0).epsilon(EPSILON));
}

// test that payoff uses the minimum spot if UseMin = true
TEST_CASE("CashFlows uses minimum spot when UseMin is true", "[PathDependentLookback]")
{
    std::vector<double> lookAtTimes{0.25, 0.5, 0.75};
    double deliveryTime = 1.0;

    PayOffPut putPayOff(100.0);
    PayOffBridge payoff(putPayOff);

    PathDependentLookback product(
        lookAtTimes,
        deliveryTime,
        payoff,
        true
    );

    std::vector<double> spotValues{110.0, 80.0, 95.0};
    std::vector<CashFlow> flows(1);

    unsigned int numberFlows = product.CashFlows(spotValues, flows);

    REQUIRE(numberFlows == 1);
    REQUIRE(flows[0].TimeIndex == 0);
    REQUIRE(flows[0].Amount == Approx(20.0).epsilon(EPSILON));
}

// test that payoff uses the maximum spot if UseMin = false
TEST_CASE("CashFlows uses maximum spot when UseMin is false", "[PathDependentLookback]")
{
    std::vector<double> lookAtTimes{0.25, 0.5, 0.75};
    double deliveryTime = 1.0;

    PayOffCall callPayOff(100.0);
    PayOffBridge payoff(callPayOff);

    PathDependentLookback product(
        lookAtTimes,
        deliveryTime,
        payoff,
        false
    );

    std::vector<double> spotValues{110.0, 80.0, 95.0};
    std::vector<CashFlow> flows(1);

    unsigned int numberFlows = product.CashFlows(spotValues, flows);

    REQUIRE(numberFlows == 1);
    REQUIRE(flows[0].TimeIndex == 0);
    REQUIRE(flows[0].Amount == Approx(10.0).epsilon(EPSILON));
}