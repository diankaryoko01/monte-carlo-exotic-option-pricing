#include "../../Include/Payoff/PayOff.hpp"
#include <algorithm>

// CALL
PayOffCall::PayOffCall(double Strike_) : Strike(Strike_)
{
}
// call option payoff = max(Spot - Strike, 0)
double PayOffCall::operator()(double Spot) const
{
    return std::max(Spot - Strike, 0.0);
}

PayOff *PayOffCall::clone() const
{
    return new PayOffCall(*this);
}

// PUT
PayOffPut::PayOffPut(double Strike_) : Strike(Strike_)
{
}
// put option payoff = max(Strike - Spot, 0)
double PayOffPut::operator()(double Spot) const
{
    return std::max(Strike - Spot, 0.0);
}

PayOff *PayOffPut::clone() const
{
    return new PayOffPut(*this);
}
