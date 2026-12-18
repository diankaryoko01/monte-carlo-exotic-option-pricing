#pragma once

#include "PathDependent.hpp"
#include "../Payoff/PayOffBridge.hpp"
#include <vector>

class PathDependentBarrier : public PathDependent
{
public:
    PathDependentBarrier(const std::vector<double> &LookAtTimes_, // barrier checking dates
                         double DeliveryTime_,                    // when cash flows are paid
                         const PayOffBridge &ThePayOff_,          // payoff function
                         double Barrier_,                         // barrier
                         double Rebate_);                         // revate

    virtual unsigned int MaxNumberOfCashFlows() const;
    virtual std::vector<double> PossibleCashFlowTimes() const;
    virtual unsigned int CashFlows(const std::vector<double> &SpotValues,
                                   std::vector<CashFlow> &GeneratedFlows) const;
    virtual ~PathDependentBarrier() {}
    virtual PathDependent *clone() const;

private:
    double DeliveryTime;
    PayOffBridge ThePayOff;
    double Barrier;
    double Rebate;
    unsigned int NumberOfTimes;
};
