#include "../../Include/Products/PathDependentGeometricAsian.hpp"
#include <cmath>

PathDependentGeometricAsian::PathDependentGeometricAsian(const std::vector<double> &LookAtTimes_,
                                                         double DeliveryTime_,
                                                         const PayOffBridge &ThePayOff_)

    : PathDependent(LookAtTimes_),
      DeliveryTime(DeliveryTime_),
      ThePayOff(ThePayOff_),
      NumberOfTimes(LookAtTimes_.size())
{
}

// one cash flow per path
unsigned int PathDependentGeometricAsian::MaxNumberOfCashFlows() const
{
    return 1;
}

// only possible payment time is DeliveryTime.
std::vector<double> PathDependentGeometricAsian::PossibleCashFlowTimes() const
{
    std::vector<double> result(1);
    result[0] = DeliveryTime;
    return result;
}

// compute GeometricAsian payoff from the geometricaverage of the observed spot values
unsigned int PathDependentGeometricAsian::CashFlows(const std::vector<double> &SpotValues,
                                                    std::vector<CashFlow> &GeneratedFlows) const

{

    double LogSum = 0.0;

    for (unsigned int i = 0; i < NumberOfTimes; ++i)
    {
        LogSum += std::log(SpotValues[i]);
    }

    const double GeometricAverage = std::exp(LogSum / NumberOfTimes);

    GeneratedFlows[0].TimeIndex = 0;
    GeneratedFlows[0].Amount = ThePayOff(GeometricAverage);

    return 1;
}

// Return a polymorphic copy of the GA product
PathDependent *PathDependentGeometricAsian::clone() const
{
    return new PathDependentGeometricAsian(*this);
}
