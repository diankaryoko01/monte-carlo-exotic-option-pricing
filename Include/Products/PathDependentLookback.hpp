#pragma once

#include "PathDependent.hpp"
#include "../Payoff/PayOffBridge.hpp"
#include <vector>

class PathDependentLookback : public PathDependent
{
public:
    PathDependentLookback(const std::vector<double> &LookAtTimes_, // monitoring dates
                          double DeliveryTime_,                    // when cash flows are paid
                          const PayOffBridge &ThePayOff_,          // payoff function
                          bool UseMin_);                           // true = track minimum (put), false = track maximum (call)

    virtual unsigned int MaxNumberOfCashFlows() const;
    virtual std::vector<double> PossibleCashFlowTimes() const;
    virtual unsigned int CashFlows(const std::vector<double> &SpotValues,
                                   std::vector<CashFlow> &GeneratedFlows) const;
    virtual ~PathDependentLookback() {}
    virtual PathDependent *clone() const;

private:
    double DeliveryTime;
    PayOffBridge ThePayOff;
    bool UseMin;
    unsigned int NumberOfTimes;
};