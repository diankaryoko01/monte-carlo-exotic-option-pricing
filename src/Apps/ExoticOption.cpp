#include "../../Include/Apps/ExoticOption.hpp"

#include "../../Include/Payoff/PayOff.hpp"
#include "../../Include/Payoff/PayOffBridge.hpp"

#include "../../Include/Products/PathDependentArithmeticAsian.hpp"
#include "../../Include/Products/PathDependentGeometricAsian.hpp"
#include "../../Include/Products/PathDependentBarrier.hpp"
#include "../../Include/Products/PathDependentLookback.hpp"

#include <stdexcept>

ExoticOption::ExoticOption(ProductType Type,
                           double Strike,
                           double Expiry,
                           unsigned int NumberOfDates,
                           bool IsCall,
                           double Barrier,
                           double Rebate)
    : Type_(Type),
      Strike_(Strike),
      Expiry_(Expiry),
      NumberOfDates_(NumberOfDates),
      IsCall_(IsCall),
      Barrier_(Barrier),
      Rebate_(Rebate)

{
}

// Individual named constructors for each option type that a user can caller
// to correctly configure option contract.

ExoticOption ExoticOption::CreateArithmeticAsian(double Strike,
                                                 double Expiry,
                                                 unsigned int NumberOfDates,
                                                 bool IsCall)
{
    return ExoticOption(ProductType::ArithmeticAsian,
                        Strike,
                        Expiry,
                        NumberOfDates,
                        IsCall,
                        0.0,
                        0.0);
}

ExoticOption ExoticOption::CreateGeometricAsian(double Strike,
                                                double Expiry,
                                                unsigned int NumberOfDates,
                                                bool IsCall)
{
    return ExoticOption(ProductType::GeometricAsian,
                        Strike,
                        Expiry,
                        NumberOfDates,
                        IsCall,
                        0.0,
                        0.0);
}

ExoticOption ExoticOption::CreateBarrier(double Strike,
                                         double Expiry,
                                         unsigned int NumberOfDates,
                                         bool IsCall,
                                         double Barrier,
                                         double Rebate)
{
    return ExoticOption(ProductType::Barrier,
                        Strike,
                        Expiry,
                        NumberOfDates,
                        IsCall,
                        Barrier,
                        Rebate);
}

ExoticOption ExoticOption::CreateLookback(double Strike,
                                          double Expiry,
                                          unsigned int NumberOfDates,
                                          bool IsCall)
{
    return ExoticOption(ProductType::Lookback,
                        Strike,
                        Expiry,
                        NumberOfDates,
                        IsCall,
                        0.0,
                        0.0);
}

//  LookAtTimes[i] = (i+1) * Expiry_/NumberOfDates_ gives equally spaced
//  obs. dates between 0 and Expiry time (not including t=0)
//  These times determine both the sim. steps and when the
//  product checks the barrier/payoff

std::vector<double> ExoticOption::BuildLookAtTimes() const
{
    std::vector<double> LookAtTimes(NumberOfDates_);

    for (size_t i = 0; i < NumberOfDates_; ++i)
    {
        LookAtTimes[i] = (i + 1.0) * Expiry_ / NumberOfDates_;
    }

    return LookAtTimes;
}

PayOffBridge ExoticOption::BuildPayOff() const
{
    if (IsCall_)
    {
        return PayOffBridge(PayOffCall(Strike_));
    }

    else
    {
        return PayOffBridge(PayOffPut(Strike_));
    }
}

// Returns the PathDependent Option when called by an ExoticOption
Wrapper<PathDependent> ExoticOption::CreateProduct() const

{
    std::vector<double> LookAtTimes = BuildLookAtTimes();

    PayOffBridge ThePayOff = BuildPayOff();

    switch (Type_)
    {
    case ProductType::ArithmeticAsian:
    {
        return Wrapper<PathDependent>(
            PathDependentArithmeticAsian(
                LookAtTimes,
                Expiry_,
                ThePayOff));
    }

    case ProductType::GeometricAsian:
    {
        return Wrapper<PathDependent>(
            PathDependentGeometricAsian(
                LookAtTimes,
                Expiry_,
                ThePayOff));
    }

    case ProductType::Barrier:
    {
        return Wrapper<PathDependent>(
            PathDependentBarrier(
                LookAtTimes,
                Expiry_,
                ThePayOff,
                Barrier_,
                Rebate_));
    }

    case ProductType::Lookback:
    {
        return Wrapper<PathDependent>(
            PathDependentLookback(
                LookAtTimes,
                Expiry_,
                ThePayOff,
                !IsCall_));
    }

    default:
    {
        throw std::runtime_error("Unsupported product type.");
    }
    }
}

// Function to allow access to underlying option contract information
ExoticOption::OptionInfo ExoticOption::GetOptionInfo() const
{
    return OptionInfo{
        Type_,
        Strike_,
        Expiry_,
        NumberOfDates_,
        IsCall_,
        Barrier_,
        Rebate_};
}
