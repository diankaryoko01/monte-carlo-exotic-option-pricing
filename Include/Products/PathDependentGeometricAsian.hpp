#pragma once

#include "PathDependent.hpp"
#include "../Payoff/PayOffBridge.hpp"
#include <vector>

class PathDependentGeometricAsian : public PathDependent
{
public:
    PathDependentGeometricAsian(const std::vector<double> &LookAtTimes_, // observation dates
                                double DeliveryTime_,                    // when cash flow is paid
                                const PayOffBridge &ThePayOff_);         // payoff function

    // generates one cashflow
    virtual unsigned int MaxNumberOfCashFlows() const;

    // returns the single paymenttime
    virtual std::vector<double> PossibleCashFlowTimes() const;

    // Computes the payoff from the geometric average of spotvalues
    //  and write the resulting cashflows intoGeneratedFlows
    virtual unsigned int CashFlows(const std::vector<double> &SpotValues,
                                   std::vector<CashFlow> &GeneratedFlows) const;

    // polymorphic copy of the product
    virtual PathDependent *clone() const;

    // virtual destructor
    virtual ~PathDependentGeometricAsian() {}

private:
    double DeliveryTime;        // payoff payment time
    PayOffBridge ThePayOff;     // payoff function
    unsigned int NumberOfTimes; // number of obersavation dates
};