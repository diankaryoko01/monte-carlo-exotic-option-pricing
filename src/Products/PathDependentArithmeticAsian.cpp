#include "../../Include/Products/PathDependentArithmeticAsian.hpp"
#include <cmath>

PathDependentArithmeticAsian::PathDependentArithmeticAsian(const std::vector<double> &LookAtTimes_,
                                                           double DeliveryTime_,
                                                           const PayOffBridge &ThePayOff_)

    : PathDependent(LookAtTimes_),
      DeliveryTime(DeliveryTime_),
      ThePayOff(ThePayOff_),
      NumberOfTimes(LookAtTimes_.size())
{
}

// one cash flow per path
unsigned int PathDependentArithmeticAsian::MaxNumberOfCashFlows() const
{
    return 1;
}

// only possible payment time is DeliveryTime.
std::vector<double> PathDependentArithmeticAsian::PossibleCashFlowTimes() const
{
    std::vector<double> result(1);
    result[0] = DeliveryTime;
    return result;
}

// compute Arithmetic Asian payoff from the arithmetic average of the observed spot values
unsigned int PathDependentArithmeticAsian::CashFlows(const std::vector<double> &SpotValues,
                                                     std::vector<CashFlow> &GeneratedFlows) const

{

    double Sum = 0.0;

    for (unsigned int i = 0; i < NumberOfTimes; ++i)
    {
        Sum += SpotValues[i];
    }

    const double ArithmeticAverage = Sum / NumberOfTimes;

    GeneratedFlows[0].TimeIndex = 0;
    GeneratedFlows[0].Amount = ThePayOff(ArithmeticAverage);

    return 1;
}

// Return a polymorphic copy of the AA product
PathDependent *PathDependentArithmeticAsian::clone() const
{
    return new PathDependentArithmeticAsian(*this);
}
