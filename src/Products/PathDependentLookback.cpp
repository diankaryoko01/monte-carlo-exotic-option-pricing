#include "../../Include/Products/PathDependentLookback.hpp"

#include <algorithm>

PathDependentLookback::PathDependentLookback(const std::vector<double> &LookAtTimes_,
                                             double DeliveryTime_,
                                             const PayOffBridge &ThePayOff_,
                                             bool UseMin_)
    : PathDependent(LookAtTimes_),
      DeliveryTime(DeliveryTime_),
      ThePayOff(ThePayOff_),
      UseMin(UseMin_),
      NumberOfTimes(LookAtTimes_.size())
{
}

// one cash flow per path
unsigned int PathDependentLookback::MaxNumberOfCashFlows() const
{
    return 1;
}

// cash flow occurs only at delivery
std::vector<double> PathDependentLookback::PossibleCashFlowTimes() const
{
    std::vector<double> result(1);
    result[0] = DeliveryTime;
    return result;
}

// Compute payoff
unsigned int PathDependentLookback::CashFlows(const std::vector<double> &SpotValues,
                                              std::vector<CashFlow> &GeneratedFlows) const
{
    double extremeValue;
    // minimum lookback
    if (UseMin)
    {
        extremeValue = *std::min_element(SpotValues.begin(), SpotValues.begin() + NumberOfTimes);
    }
    // maximum lookback
    else
    {
        extremeValue = *std::max_element(SpotValues.begin(), SpotValues.begin() + NumberOfTimes);
    }

    // payoff paid at delivery
    GeneratedFlows[0].TimeIndex = 0;
    GeneratedFlows[0].Amount = ThePayOff(extremeValue);
    return 1;
}

PathDependent *PathDependentLookback::clone() const
{
    return new PathDependentLookback(*this);
}
