#include "../../Include/Engines/ControlVariateEngine.hpp"
#include "../../Include/Products/PathDependentArithmeticAsian.hpp"
#include "../../Include/Products/PathDependentGeometricAsian.hpp"
#include "../../Include/Products/PathDependentBarrier.hpp"
#include "../../Include/Products/PathDependentLookback.hpp"
#include "../../Include/Payoff/PayOff.hpp"
#include "../../Include/Payoff/PayOffBridge.hpp"
#include "../../Include/Utils/GeoAsianAnalytical.hpp"
#include "../../Include/Utils/BlackScholesAnalytical.hpp"

#include <cmath>
#include <stdexcept>


// Auto-detecting constructor that detects the needed control variate

ControlVariateEngine::ControlVariateEngine(
    const Wrapper<PathDependent> &TargetProduct,
    const Parameters &r,
    const Parameters &d,
    const Parameters &vol,
    const Wrapper<RandomBase> &TheGenerator,
    double Spot,
    double Strike,
    double Expiry,
    bool   isCall,
    double c)
    : ExoticBSEngine(TargetProduct, r, d, vol, TheGenerator, Spot)
{
    // SpotValues is sized to the target product's time grid
    NumberOfSpotValues_ = static_cast<unsigned long>(
        TargetProduct->GetLookAtTimes().size());

    if (NumberOfSpotValues_ == 0)
        throw std::runtime_error(
            "ControlVariateEngine: TargetProduct has zero look-at times.");

    c_ = c;

    // Flat rate and vol for analytical pricing formulas
    double rFlat     = r.Integral(0.0, Expiry) / Expiry;
    double dFlat     = d.Integral(0.0, Expiry) / Expiry;
    double sigmaFlat = std::sqrt(vol.IntegralSquare(0.0, Expiry) / Expiry);

    // Check product type
    const PathDependent *raw = &(*TargetProduct);

    const bool isArithmeticAsian =
        (dynamic_cast<const PathDependentArithmeticAsian *>(raw) != nullptr);
    const bool isGeometricAsian  =
        (dynamic_cast<const PathDependentGeometricAsian  *>(raw) != nullptr);


    if (isArithmeticAsian || isGeometricAsian)
    {
        // Geometric Asian control variate

        cvType_ = CVType::GeometricAsian;

        const std::vector<double> &times = TargetProduct->GetLookAtTimes();
        double delivery = times.back();

        // Build the payoff for the control vatiate product
        PayOffCall callPO(Strike);
        PayOffPut  putPO(Strike);
        PayOffBridge cvPayOff(isCall ? static_cast<PayOff &>(callPO)
                                     : static_cast<PayOff &>(putPO));

        // PathDependentAsian with UseGeometric set to true
        PathDependentGeometricAsian geoCV(times, delivery, cvPayOff);
        CVProduct_ = Wrapper<PathDependent>(geoCV);

        // Pre-compute discount factors
        std::vector<double> cfTimes = CVProduct_->PossibleCashFlowTimes();
        CVDiscounts_.resize(cfTimes.size());
        for (size_t i = 0; i < cfTimes.size(); ++i)
            CVDiscounts_[i] = std::exp(-r.Integral(0.0, cfTimes[i]));

        CVCashFlows_.resize(CVProduct_->MaxNumberOfCashFlows());

        // Closed-form geometric Asian price
        unsigned int n = static_cast<unsigned int>(times.size());
        AnalyticalCVPrice_ = geoAsianAnalytical(
            Spot, Strike, rFlat, dFlat, sigmaFlat, Expiry, n, isCall);
    }
    else
    {
        // Vanilla European control variate
        // for barrier, lookback, and otherwise default
        cvType_           = CVType::VanillaEuropean;
        Strike_           = Strike;
        IsCall_           = isCall;
        TerminalDiscount_ = std::exp(-r.Integral(0.0, Expiry));

        AnalyticalCVPrice_ = blackScholesAnalytical(
            Spot, Strike, rFlat, dFlat, sigmaFlat, Expiry, isCall);
    }
}

// Caller provides control variate

ControlVariateEngine::ControlVariateEngine(
    const Wrapper<PathDependent> &TargetProduct,
    const Wrapper<PathDependent> &CVProduct,
    const Parameters &r,
    const Parameters &d,
    const Parameters &vol,
    const Wrapper<RandomBase> &TheGenerator,
    double Spot,
    double AnalyticalCVPrice,
    double c)
    : ExoticBSEngine(TargetProduct, r, d, vol, TheGenerator, Spot)
    , CVProduct_(CVProduct), AnalyticalCVPrice_(AnalyticalCVPrice), c_(c), cvType_(CVType::GeometricAsian)
{

    NumberOfSpotValues_ = static_cast<unsigned long>(
        TargetProduct->GetLookAtTimes().size());

    if (NumberOfSpotValues_ == 0)
        throw std::runtime_error(
            "ControlVariateEngine: TargetProduct has zero look-at times.");

    std::vector<double> cfTimes = CVProduct_->PossibleCashFlowTimes();
    CVDiscounts_.resize(cfTimes.size());
    for (size_t i = 0; i < cfTimes.size(); ++i)
        CVDiscounts_[i] = std::exp(-r.Integral(0.0, cfTimes[i]));

    CVCashFlows_.resize(CVProduct_->MaxNumberOfCashFlows());
}

// New helper for estimating a better c
double ControlVariateEngine::EstimateOptimalC(unsigned long NumberOfPilotPaths)
{
    if (NumberOfPilotPaths < 2)
        return 1.0;

    std::vector<double> SpotValues(NumberOfSpotValues_);

    double sumX  = 0.0;
    double sumY  = 0.0;
    double sumXY = 0.0;
    double sumY2 = 0.0;

    for (unsigned long i = 0; i < NumberOfPilotPaths; ++i)
    {
        GetOnePath(SpotValues);

        double x = DoOnePath(SpotValues);
        double y = ComputeCVPathPV(SpotValues);

        sumX  += x;
        sumY  += y;
        sumXY += x * y;
        sumY2 += y * y;
    }

    double n = static_cast<double>(NumberOfPilotPaths);
    double meanX = sumX / n;
    double meanY = sumY / n;

    double covXY = sumXY / n - meanX * meanY;
    double varY  = sumY2 / n - meanY * meanY;

    if (varY <= 1e-14)
        return 1.0;

    return covXY / varY;
}

void ControlVariateEngine::DoSimulation(StatisticsMC &Gatherer,
                                        unsigned long NumberOfPaths)
{
    // Estimate c before simulation
    unsigned long pilotPaths = std::min<unsigned long>(5000, NumberOfPaths / 10);
    if (pilotPaths < 1000 && NumberOfPaths >= 1000)
        pilotPaths = 1000;
    if (pilotPaths >= NumberOfPaths)
        pilotPaths = NumberOfPaths / 2;

    if (pilotPaths >= 2)
        c_ = EstimateOptimalC(pilotPaths);

    
    std::vector<double> SpotValues(NumberOfSpotValues_);

    for (unsigned long i = 0; i < NumberOfPaths; ++i)
    {
        GetOnePath(SpotValues);

        double targetPV   = DoOnePath(SpotValues);
        double cvPV       = ComputeCVPathPV(SpotValues);
        double adjustedPV = targetPV + c_ * (AnalyticalCVPrice_ - cvPV);

        Gatherer.DumpOneResult(adjustedPV);
    }
}


double ControlVariateEngine::ComputeCVPathPV(
    const std::vector<double> &SpotValues) const
{
    if (cvType_ == CVType::GeometricAsian)
    {
        unsigned int numFlows = CVProduct_->CashFlows(SpotValues, CVCashFlows_);
        double pv = 0.0;
        for (unsigned int i = 0; i < numFlows; ++i)
            pv += CVCashFlows_[i].Amount * CVDiscounts_[CVCashFlows_[i].TimeIndex];
        return pv;
    }

    // Vanilla European otherwise
    double ST     = SpotValues.back();
    double payoff = IsCall_ ? std::max(ST - Strike_, 0.0)
                            : std::max(Strike_ - ST, 0.0);
    return TerminalDiscount_ * payoff;
}
