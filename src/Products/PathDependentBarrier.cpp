#include "../../Include/Products/PathDependentBarrier.hpp"

PathDependentBarrier::PathDependentBarrier(const std::vector<double> &LookAtTimes_,
                                           double DeliveryTime_,
                                           const PayOffBridge &ThePayOff_,
                                           double Barrier_,
                                           double Rebate_)
    : PathDependent(LookAtTimes_),
      DeliveryTime(DeliveryTime_),
      ThePayOff(ThePayOff_),
      Barrier(Barrier_),
      Rebate(Rebate_),
      NumberOfTimes(LookAtTimes_.size())
{
}
// one cash flow per path
unsigned int PathDependentBarrier::MaxNumberOfCashFlows() const
{
    return 1;
}

// possible payment times (rebate time or delivery time)
std::vector<double> PathDependentBarrier::PossibleCashFlowTimes() const
{

    std::vector<double> tmp(GetLookAtTimes());
    tmp.push_back(DeliveryTime);
    return tmp;
}

// compute cash flow
unsigned int PathDependentBarrier::CashFlows(const std::vector<double> &SpotValues,
                                             std::vector<CashFlow> &GeneratedFlows) const
{
    // barrier hit
    for (unsigned int i = 0; i < NumberOfTimes; ++i)
    {
        // down-and-out
        if (SpotValues[i] <= Barrier) // use '>=' for up-and-out
        {
            GeneratedFlows[0].TimeIndex = i;
            GeneratedFlows[0].Amount = Rebate;
            return 1;
        }
    }

    // no barrier hit
    GeneratedFlows[0].TimeIndex = NumberOfTimes;
    GeneratedFlows[0].Amount = ThePayOff(SpotValues.back());
    return 1;
}

PathDependent *PathDependentBarrier::clone() const
{
    return new PathDependentBarrier(*this);
}