#define CATCH_CONFIG_MAIN
#include "../extern/catch2/catch.hpp"

#include "../Include/Products/AnalyticSolution/AnalyticSolution.hpp"
#include "../Include/Apps/ExoticOption.hpp"
#include "../Include/Utils/MarketData.hpp"

#include <cmath>

class TestAnalyticSolution : public AnalyticSolution
{
public:
    double PriceOption(const ExoticOption &, const MarketData &) const override
    {
        return 0.0;
    }

    using AnalyticSolution::CalculateD1;
    using AnalyticSolution::CalculateD2;
    using AnalyticSolution::CostOfCarry;
    using AnalyticSolution::DiscountFactor;
    using AnalyticSolution::DiscountSpot;
    using AnalyticSolution::DiscountStrike;
    using AnalyticSolution::GetOptionInfo;
    using AnalyticSolution::NormalCDF;
    using AnalyticSolution::VolSqrtT;
};

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET A - Core Helper Function Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// These test check the share mathematical helper methods exposed by the AnalyticSolution base
// If any of these helpers are wrong, every derived closed-form pricer build on top of them will drift
// from the true solution

// The standard normal CDF should satisfy N(0) = 0.5 exactly in theory
//  This is a simple anchor test that the utility is wired correctly

TEST_CASE("AnalyticSolution NormalCDF at zero equals 0.5", "[analytic][base][helpers]")
{
    REQUIRE(TestAnalyticSolution::NormalCDF(0.0) == 0.5);
}

// VolSqrtT(), basic Black-Scholes building block used repeatedly throughout CalculateD1, CalculateD2 style formulas
// and all the option-specific AnalyticSolution pricers

TEST_CASE("AnalyticSolution VolSqrtT returns sigma times sqrt T", "[analytic][base][helpers]")
{
    const double Sigma = 0.3;
    const double T = 2.25;

    REQUIRE(TestAnalyticSolution::VolSqrtT(Sigma, T) == Sigma * std::sqrt(T));
}

// By definition d2 = d1 - sigma * sqrt(T)
// This just checks that the implementation preserves that exact relationship

TEST_CASE("AnalyticSolution CalculateD2 equal d2 minus sigma sqrt T", "[analytic][base][helpers]")
{
    const double Spot = 100.0;
    const double Strike = 95.0;
    const double InterestRate = 0.05;
    const double DividendYield = 0.02;
    const double Volatility = 0.25;
    const double Expiry = 1.5;

    const double D1 = TestAnalyticSolution::CalculateD1(Spot, Strike, InterestRate, DividendYield, Volatility, Expiry);
    const double D2 = TestAnalyticSolution::CalculateD2(D1, Volatility, Expiry);

    REQUIRE(D2 == Approx(D1 - Volatility * std::sqrt(Expiry)).epsilon(1e-12));
}

// Cost of carry for an equity with continuous divident yield is b = r-q;

TEST_CASE("AnalyticSolution CostOFCarry returns r -q ", "[analytic][base][helpers]")
{
    REQUIRE(TestAnalyticSolution::CostOfCarry(0.07, 0.03) == Approx(0.04).epsilon(1e-12));
}

// DiscountFactor() should return the standard risk-free discount term exp(-r *T)

TEST_CASE("AnalyticSolution DiscountFactor returns exp(- r* T)", "[analytic][base][helpers]")
{
    const double InterestRate = 0.05;
    const double Expiry = 1.75;

    REQUIRE(TestAnalyticSolution::DiscountFactor(InterestRate, Expiry) == std::exp(-InterestRate * Expiry));
}

// DiscountSpot() should apply the divident#d discount exp(-q * T) to the Spot

TEST_CASE("AnalyticSolution DiscountSpot returns S*exp(- q* T)", "[analytic][base][helpers]")
{
    const double Spot = 125.0;
    const double DividendYield = 0.0015;
    const double Expiry = 2.0;

    REQUIRE(TestAnalyticSolution::DiscountSpot(Spot, DividendYield, Expiry) == Spot * std::exp(-DividendYield * Expiry));
}

// DiscountStrike() should apply the risk-free discount  discount exp(-r * T) to the Strike

TEST_CASE("AnalyticSolution DiscountStrike returns S*exp(- r* T)", "[analytic][base][helpers]")
{
    const double Strike = 85.0;
    const double InterestRate = 0.1;
    const double Expiry = 2.0;

    REQUIRE(TestAnalyticSolution::DiscountStrike(Strike, InterestRate, Expiry) == Strike * std::exp(-InterestRate * Expiry));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//
// TEST SET B - Option Contract Information Extraction Unit Tests
//
////////////////////////////////////////////////////////////////////////////////////////////////////
//
// Derived analytic pricers inspect use the ExoticOption internel data before they can calculate the pricers
// These checks  confirms that the base helper extracts the contract fields without distortion.

TEST_CASE("AnalyticSolution GetOptionInfo returns the store ExoticOption fields", "[analytic][base][metadata]")
{
    const ExoticOption TheOption = ExoticOption::CreateBarrier(100.0, 1.0, 12, true, 80.0, 3.0);

    const ExoticOption::OptionInfo TheOptionInfo = TestAnalyticSolution::GetOptionInfo(TheOption);

    REQUIRE(TheOptionInfo.Type == ExoticOption::ProductType::Barrier);
    REQUIRE(TheOptionInfo.Strike == 100.0);
    REQUIRE(TheOptionInfo.Expiry == 1.0);
    REQUIRE(TheOptionInfo.NumberOfDates == 12u);
    REQUIRE(TheOptionInfo.IsCall == true);
    REQUIRE(TheOptionInfo.Barrier == 80.0);
    REQUIRE(TheOptionInfo.Rebate == 3.0);
}
