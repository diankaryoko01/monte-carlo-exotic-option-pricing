#pragma once
#include "../Products/PathDependent.hpp"
#include "../Payoff/PayOffBridge.hpp"
#include "../Utils/Wrapper.hpp"

#include <vector>

class ExoticOption
{
public:
    // Create public enum class to allow ExoticPricer the ability to read the ProductType

    enum class ProductType
    {
        ArithmeticAsian,
        GeometricAsian,
        Barrier,
        Lookback
    };

    // Individual named constructors for each option type that a user can caller to price

    static ExoticOption CreateArithmeticAsian(double Strike,
                                              double Expiry,
                                              unsigned int NumberOfDates,
                                              bool IsCall);

    static ExoticOption CreateGeometricAsian(double Strike,
                                             double Expiry,
                                             unsigned int NumberOfDates,
                                             bool IsCall);

    static ExoticOption CreateBarrier(double Strike,
                                      double Expiry,
                                      unsigned int NumberOfDates,
                                      bool IsCall,
                                      double Barrier,
                                      double Rebate);

    static ExoticOption CreateLookback(double Strike,
                                       double Expiry,
                                       unsigned int NumberOfDates,
                                       bool IsCall);

    // Builds the internal PathDependent product used by the MC engine
    Wrapper<PathDependent> CreateProduct() const;

    // struct that bundles all the contract information and terms used downstream
    struct OptionInfo
    {
        ProductType Type;
        double Strike;
        double Expiry;
        unsigned int NumberOfDates;
        bool IsCall;
        double Barrier;
        double Rebate;
    };

    // returns the store option contract info
    OptionInfo GetOptionInfo() const;

private:
    ExoticOption(ProductType Type,
                 double Strike,
                 double Expiry,
                 unsigned int NumberOfDates,
                 bool IsCall,
                 double Barrier,
                 double Rebate);

    // Build the equally spaced monitoring times
    std::vector<double> BuildLookAtTimes() const;

    // Constructs either a call or put payoff using the stored strike
    PayOffBridge BuildPayOff() const;

    // Useful Option contract information kept as private variables
    ProductType Type_;
    double Strike_;
    double Expiry_;
    unsigned int NumberOfDates_;
    bool IsCall_;
    double Barrier_;
    double Rebate_;
};
