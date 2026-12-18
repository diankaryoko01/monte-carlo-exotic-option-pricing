#include "../../Include/Products/PathDependentAsian.hpp"
#include <cmath>

// EXPLAIN EVERYTHING HERE

PathDependentAsian::PathDependentAsian(const std::vector<double> &LookAtTimes_,
                                       double DeliveryTime_,
                                       const PayOffBridge &ThePayOff_,
                                       bool UseGeometric_)
    : PathDependent(LookAtTimes_),
      DeliveryTime(DeliveryTime_),
      ThePayOff(ThePayOff_),
      UseGeometric(UseGeometric_),
      NumberOfTimes(LookAtTimes_.size())
{
}

// one cash flow per path
unsigned int PathDependentAsian::MaxNumberOfCashFlows() const
{
    return 1;
}

// cashflow at delivery

std::vector<double> PathDependentAsian::PossibleCashFlowTimes() const
{
    std::vector<double> result(1);
    result[0] = DeliveryTime;
    return result;
}

// compute Asian payoff
unsigned int PathDependentAsian::CashFlows(const std::vector<double> &SpotValues,
                                           std::vector<CashFlow> &GeneratedFlows) const

{
    double average = 0.0;

    // geometric average
    if (UseGeometric)
    {
        double logSum = 0.0;

        for (unsigned int i = 0; i < NumberOfTimes; ++i)
        {
            logSum += std::log(SpotValues[i]);
        }

        average = std::exp(logSum / NumberOfTimes);
    }

    // arithmetic average
    else
    {
        double sum = 0.0;

        for (unsigned int i = 0; i < NumberOfTimes; ++i)
        {
            sum += SpotValues[i];
        }

        average = sum / NumberOfTimes;
    }

    GeneratedFlows[0].TimeIndex = 0;
    GeneratedFlows[0].Amount = ThePayOff(average);

    return 1;
}

PathDependent *PathDependentAsian::clone() const
{
    return new PathDependentAsian(*this);
}
