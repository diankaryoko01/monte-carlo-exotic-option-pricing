#pragma once

// Engine level variance reduction, control variates
// Must be engine level because, unlike antithetic, it is used after transform to normal

// Asian option uses analytical geometric asian solution ~0.99 correlation
// Barrier & Lookback use vanilla european, with correlation usually ranging between .7 and .9


#include "ExoticBSEngine.hpp"
#include "../Products/PathDependent.hpp"
#include "../Utils/CashFlow.hpp"
#include "../Utils/Parameters.hpp"
#include "../Utils/Wrapper.hpp"
#include "../Stats/StatisticsMC.hpp"
#include "../RNG/RandomBase.hpp"

#include <vector>

class ControlVariateEngine : public ExoticBSEngine
{
public:
    // automatically builds the appropriate control variate
    ControlVariateEngine(const Wrapper<PathDependent> &TargetProduct,
                         const Parameters &r,
                         const Parameters &d,
                         const Parameters &vol,
                         const Wrapper<RandomBase> &TheGenerator,
                         double Spot,
                         double Strike,
                         double Expiry,
                         bool   isCall,
                         double c = 1.0);
    
    // You can otherwise give your own PathDependent type object to be used as control variate
    
    ControlVariateEngine(const Wrapper<PathDependent> &TargetProduct,
                         const Wrapper<PathDependent> &CVProduct,
                         const Parameters &r,
                         const Parameters &d,
                         const Parameters &vol,
                         const Wrapper<RandomBase> &TheGenerator,
                         double Spot,
                         double AnalyticalCVPrice,
                         double c = 1.0);

    virtual ~ControlVariateEngine() {}

    // Complements rather than overwrites ExoticEngine::DoSimulation
    void DoSimulation(StatisticsMC &Gatherer, unsigned long NumberOfPaths);

private:
    // Control variate type.
    enum class CVType
    {
        GeometricAsian,
        VanillaEuropean 
    };
    CVType cvType_;

    // members for Geometric Asian
    Wrapper<PathDependent>        CVProduct_;
    std::vector<double>           CVDiscounts_;
    mutable std::vector<CashFlow> CVCashFlows_;

    // members for vanilla european
    double Strike_           = 0.0;
    bool   IsCall_           = true;
    double TerminalDiscount_ = 0.0;

    // members for both
    double        AnalyticalCVPrice_;
    double        c_;
    unsigned long NumberOfSpotValues_;

    double EstimateOptimalC(unsigned long NumberOfPilotPaths);
    double ComputeCVPathPV(const std::vector<double> &SpotValues) const;
};
