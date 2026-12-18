#define CATCH_CONFIG_MAIN
#include "../extern/catch2/catch.hpp"

#include "../Include/Apps/ExoticOption.hpp"
#include "../Include/Products/PathDependentArithmeticAsian.hpp"
#include "../Include/Products/PathDependentGeometricAsian.hpp"
#include "../Include/Products/PathDependentBarrier.hpp"
#include "../Include/Products/PathDependentLookback.hpp"
#include "../Include/Utils/CashFlow.hpp"

#include <cmath>
#include <vector>

// Helper arithmetic mean used to validate ArithmeticAsian.
double ArithmeticMean(const std::vector<double> &Values)
{
    double Sum = 0.0;
    for (size_t i = 0; i < Values.size(); ++i)
        Sum += Values[i];

    return Sum / Values.size();
}

// Helper geometric mean used to validate GeometricAsian
double GeometricMean(const std::vector<double> &Values)
{
    double LogSum = 0.0;
    for (size_t i = 0; i < Values.size(); ++i)
        LogSum += std::log(Values[i]);

    return std::exp(LogSum / Values.size());
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET A - Option Contract Information Storag Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// ExoticOption is primary a wrapper for the specific option contract types. These tests verify that
// each named factory stores the expect contract information in OptionInfo.

TEST_CASE("ExoticOption ArithmeticAsian factory stores the correct information", "[apps][exotic_option][option_info]")
{
    const ExoticOption TheOption = ExoticOption::CreateArithmeticAsian(100.0, 1.0, 4, true);
    const auto TheOptionInfo = TheOption.GetOptionInfo();

    REQUIRE(TheOptionInfo.Type == ExoticOption::ProductType::ArithmeticAsian);
    REQUIRE(TheOptionInfo.Strike == Approx(100.0));
    REQUIRE(TheOptionInfo.Expiry == Approx(1.0));
    REQUIRE(TheOptionInfo.NumberOfDates == 4u);
    REQUIRE(TheOptionInfo.IsCall == true);
    REQUIRE(TheOptionInfo.Barrier == Approx(0.0));
    REQUIRE(TheOptionInfo.Rebate == Approx(0.0));
}

TEST_CASE("ExoticOption GeometricAsian factory stores the correct information", "[apps][exotic_option][option_info]")
{
    const ExoticOption TheOption = ExoticOption::CreateGeometricAsian(95.0, 2.0, 8, false);
    const auto TheOptionInfo = TheOption.GetOptionInfo();

    REQUIRE(TheOptionInfo.Type == ExoticOption::ProductType::GeometricAsian);
    REQUIRE(TheOptionInfo.Strike == Approx(95.0));
    REQUIRE(TheOptionInfo.Expiry == Approx(2.0));
    REQUIRE(TheOptionInfo.NumberOfDates == 8u);
    REQUIRE(TheOptionInfo.IsCall == false);
    REQUIRE(TheOptionInfo.Barrier == Approx(0.0));
    REQUIRE(TheOptionInfo.Rebate == Approx(0.0));
}

TEST_CASE("ExoticOption Barrier factory stores the correct information", "[apps][exotic_option][option_info]")
{
    const ExoticOption TheOption = ExoticOption::CreateBarrier(100.0, 1.5, 12, true, 80.0, 4.0);
    const auto TheOptionInfo = TheOption.GetOptionInfo();

    REQUIRE(TheOptionInfo.Type == ExoticOption::ProductType::Barrier);
    REQUIRE(TheOptionInfo.Strike == Approx(100.0));
    REQUIRE(TheOptionInfo.Expiry == Approx(1.5));
    REQUIRE(TheOptionInfo.NumberOfDates == 12u);
    REQUIRE(TheOptionInfo.IsCall == true);
    REQUIRE(TheOptionInfo.Barrier == Approx(80.0));
    REQUIRE(TheOptionInfo.Rebate == Approx(4.0));
}

TEST_CASE("ExoticOption Lookback factory stores the correct information", "[apps][exotic_option][option_info]")
{
    const ExoticOption TheOption = ExoticOption::CreateLookback(110.0, 0.75, 6, false);
    const auto TheOptionInfo = TheOption.GetOptionInfo();

    REQUIRE(TheOptionInfo.Type == ExoticOption::ProductType::Lookback);
    REQUIRE(TheOptionInfo.Strike == Approx(110.0));
    REQUIRE(TheOptionInfo.Expiry == Approx(0.75));
    REQUIRE(TheOptionInfo.NumberOfDates == 6u);
    REQUIRE(TheOptionInfo.IsCall == false);
    REQUIRE(TheOptionInfo.Barrier == Approx(0.0));
    REQUIRE(TheOptionInfo.Rebate == Approx(0.0));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET B - Monitoring Time Construction Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// CreateProduct() should build equally spaced monitoring times from the contract
// information. This checks that the generated PathDependent product sees the
// expected observations.

TEST_CASE("ExoticOption CreateProduct builds equally spaced observation times", "[apps][exotic_option][times]")
{
    const ExoticOption TheOption = ExoticOption::CreateArithmeticAsian(100.0, 1.2, 4, true);
    const auto TheProduct = TheOption.CreateProduct();
    const auto &LookAtTimes = TheProduct->GetLookAtTimes();

    REQUIRE(LookAtTimes.size() == 4u);
    REQUIRE(LookAtTimes[0] == Approx(0.3));
    REQUIRE(LookAtTimes[1] == Approx(0.6));
    REQUIRE(LookAtTimes[2] == Approx(0.9));
    REQUIRE(LookAtTimes[3] == Approx(1.2));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET C -Product Construction Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// ExoticOption should instantiate the correct PathDependent subclass for
// each product type.

TEST_CASE("ExoticOption CreateProduct returns PathDependentArithmeticAsian", "[apps][exotic_option][product]")
{
    const ExoticOption TheOption = ExoticOption::CreateArithmeticAsian(100.0, 1.0, 3, true);
    const auto TheProduct = TheOption.CreateProduct();
    const PathDependent *ThePathDependentPtr = &(*TheProduct);

    const bool IsArthimeticAsian = dynamic_cast<const PathDependentArithmeticAsian *>(ThePathDependentPtr) != nullptr;

    REQUIRE(IsArthimeticAsian);
}

TEST_CASE("ExoticOption CreateProduct returns PathDependentGeometricAisan", "[apps][exotic_option][product]")
{
    const ExoticOption TheOption = ExoticOption::CreateGeometricAsian(100.0, 1.0, 3, false);
    const auto TheProduct = TheOption.CreateProduct();

    const PathDependent *ThePathDependentPtr = &(*TheProduct);

    const bool IsGeometricAsian = dynamic_cast<const PathDependentGeometricAsian *>(ThePathDependentPtr) != nullptr;

    REQUIRE(IsGeometricAsian);
}

TEST_CASE("ExoticOption CreateProduct returns PathDependentBarrier", "[apps][exotic_option][product]")
{
    const ExoticOption TheOption = ExoticOption::CreateBarrier(100.0, 1.0, 3, true, 85.0, 2.0);
    const auto TheProduct = TheOption.CreateProduct();
    const PathDependent *ThePathDependentPtr = &(*TheProduct);

    const bool IsBarrier = dynamic_cast<const PathDependentBarrier *>(ThePathDependentPtr) != nullptr;

    REQUIRE(IsBarrier);
}

TEST_CASE("ExoticOption CreateProduct returns PathDependentLookback", "[apps][exotic_option][product]")
{
    const ExoticOption TheOption = ExoticOption::CreateLookback(100.0, 1.0, 3, true);
    const auto TheProduct = TheOption.CreateProduct();
    const PathDependent *ThePathDependentPtr = &(*TheProduct);

    const bool IsLookback = dynamic_cast<const PathDependentLookback *>(ThePathDependentPtr) != nullptr;

    REQUIRE(IsLookback);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET D - Simple Product Payoff Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// These tests make sure the product returned by ExoticOption behaves consistently with the intended payoff

TEST_CASE("ExoticOptionArithmeticAsian calculates the correct payoff", "[apps][exotic_option][payoff]")
{
    const ExoticOption TheOption = ExoticOption::CreateArithmeticAsian(100.0, 1.0, 3, true);
    const auto TheProduct = TheOption.CreateProduct();

    const std::vector<double> SpotValues = {90.0, 100.0, 120.0};
    std::vector<CashFlow> GeneratedFlows(TheProduct->MaxNumberOfCashFlows());

    TheProduct->CashFlows(SpotValues, GeneratedFlows);

    REQUIRE(GeneratedFlows[0].Amount == Approx(std::max(ArithmeticMean(SpotValues) - 100.0, 0.0)).epsilon(1e-12));
}

TEST_CASE("ExoticOptionGeometricAsian calculates the correct payoff", "[apps][exotic_option][payoff]")
{
    const ExoticOption TheOption = ExoticOption::CreateGeometricAsian(105.0, 1.0, 3, false);
    const auto TheProduct = TheOption.CreateProduct();

    const std::vector<double> SpotValues = {90.0, 100.0, 120.0};
    std::vector<CashFlow> GeneratedFlows(TheProduct->MaxNumberOfCashFlows());

    TheProduct->CashFlows(SpotValues, GeneratedFlows);

    REQUIRE(GeneratedFlows[0].Amount == Approx(std::max(105.0 - GeometricMean(SpotValues), 0.0)).epsilon(1e-12));
}

TEST_CASE("ExoticOptionBarrier calculates the correct payoff:  rebate on first barrier hit", "[apps][exotic_option][payoff]")
{
    const ExoticOption TheOption = ExoticOption::CreateBarrier(100.0, 1.0, 3, true, 85.0, 3.0);
    const auto TheProduct = TheOption.CreateProduct();

    const std::vector<double> SpotValues = {95.0, 84.0, 130.0};
    std::vector<CashFlow> GeneratedFlows(TheProduct->MaxNumberOfCashFlows());

    const unsigned int NumberFlows = TheProduct->CashFlows(SpotValues, GeneratedFlows);

    REQUIRE(NumberFlows == 1u);
    REQUIRE(GeneratedFlows[0].TimeIndex == 1u);
    REQUIRE(GeneratedFlows[0].Amount == Approx(3.0));
}

TEST_CASE("ExoticOptionLookback calcualtes the correct payoff: running maximum", "[apps][exotic_option][payoff]")
{
    const ExoticOption TheOption = ExoticOption::CreateLookback(100.0, 1.0, 4, true);
    const auto TheProduct = TheOption.CreateProduct();

    const std::vector<double> SpotValues = {95.0, 120.0, 110.0, 105.0};
    std::vector<CashFlow> GeneratedFlows(TheProduct->MaxNumberOfCashFlows());

    TheProduct->CashFlows(SpotValues, GeneratedFlows);

    REQUIRE(GeneratedFlows[0].Amount == Approx(20.0));
}

TEST_CASE("ExoticOption Lookback calcualtes the correct payoff: running minimum", "[apps][exotic_option][payoff]")
{
    const ExoticOption TheOption = ExoticOption::CreateLookback(100.0, 1.0, 4, false);
    const auto TheProduct = TheOption.CreateProduct();

    const std::vector<double> SpotValues = {95.0, 120.0, 110.0, 105.0};
    std::vector<CashFlow> GeneratedFlows(TheProduct->MaxNumberOfCashFlows());

    TheProduct->CashFlows(SpotValues, GeneratedFlows);

    REQUIRE(GeneratedFlows[0].Amount == Approx(5.0));
}
