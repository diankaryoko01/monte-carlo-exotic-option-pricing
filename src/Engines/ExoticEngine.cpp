#include "../../Include/Engines/ExoticEngine.hpp"
#include <cmath>

ExoticEngine::ExoticEngine(const Wrapper<PathDependent> &TheProduct_, const Parameters &r_) : TheProduct(TheProduct_), r(r_)
{
    // Get all possible cash flow times from the product
    std::vector<double> Times = TheProduct->PossibleCashFlowTimes(); // this is equivalent with Joshi's version, however this is just a more explicit version

    // Pre-compute discount factors for each possible cash flow time
    Discounts.resize(Times.size());
    for (unsigned long i = 0; i < Times.size(); ++i)
    {
        Discounts[i] = std::exp(-r.Integral(0.0, Times[i]));
    }

    // Resize the temporary cash flow vector to the maximum number of cash flows
    TheseCashFlows.resize(TheProduct->MaxNumberOfCashFlows());
}

void ExoticEngine::DoSimulation(StatisticsMC &TheGatherer, unsigned long NumberOfPaths)
{
    // Create a vector to store one simulated path of spot values
    std::vector<double> SpotValues(TheProduct->GetLookAtTimes().size());

    for (unsigned long i = 0; i < NumberOfPaths; ++i)
    {
        // Fill SpotValues with one simulated stock-price path
        GetOnePath(SpotValues);

        // Price that path and send the result to the statistics gatherer
        double thisResult = DoOnePath(SpotValues);
        TheGatherer.DumpOneResult(thisResult);
    }
}

double ExoticEngine::DoOnePath(const std::vector<double> &SpotValues) const
{
    // Ask the product to generate the cash flows for this path
    unsigned long NumberFlows = TheProduct->CashFlows(SpotValues, TheseCashFlows);

    double Value = 0.0;

    // Discount and sum all generated cash flows
    for (unsigned long i = 0; i < NumberFlows; ++i)
    {
        Value += TheseCashFlows[i].Amount * Discounts[TheseCashFlows[i].TimeIndex];
    }

    return Value;
}