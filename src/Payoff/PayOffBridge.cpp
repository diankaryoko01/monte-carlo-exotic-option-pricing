#include "../../Include/Payoff/PayOffBridge.hpp"
#include "../../Include/Payoff/PayOff.hpp"

PayOffBridge::PayOffBridge(const PayOffBridge &original)
{
    ThePayOffPtr = original.ThePayOffPtr->clone();
}

PayOffBridge::PayOffBridge(const PayOff &innerPayOff)
{
    ThePayOffPtr = innerPayOff.clone();
}

double PayOffBridge::operator()(double Spot) const
{
    return ThePayOffPtr->operator()(Spot);
}

PayOffBridge::~PayOffBridge()
{
    delete ThePayOffPtr;
}

PayOffBridge &PayOffBridge::operator=(const PayOffBridge &original)
{
    if (this != &original)
    {
        delete ThePayOffPtr;
        ThePayOffPtr = original.ThePayOffPtr->clone();
    }
    return *this;
}