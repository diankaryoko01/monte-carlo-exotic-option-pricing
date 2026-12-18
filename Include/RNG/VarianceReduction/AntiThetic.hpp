// # Random Number Hierarchy

// - BASE CLASS: RandomBase.hpp
// - SUBCLASS: RandomParkMiller.hpp + RandomParkMiller.cpp
// - DECORATOR: AntiThetic.hpp + AntiThetic.cpp

// Variance reduction decorator. Wraps any RandomBase, alternating between +Z and -Z each call.

// RELATIONSHIPS:
// - Antithetic decorates RandomBase: holds pointer to RandomBase

#pragma once

#include "../RandomBase.hpp"
#include "../../Utils/Wrapper.hpp"
#include <vector>

class AntiThetic : public RandomBase
{

public:
    // Declare constructor through Wrapper.
    AntiThetic(const Wrapper<RandomBase> &InnerGenerator);

    // Declare clone method, pointer to RandomBase.
    virtual RandomBase *clone() const override;

    // Declare method that fills vector with U(0,1).
    virtual void GetUniforms(std::vector<double> &Variates) override;

    // Declare method to reset seet of antithetic generator.
    // virtual void SetSeed(unsigned long Seed);

    // Declare method to skip a number of paths.
    virtual void Skip(unsigned long numberOfPaths);

    // Declare a reset function.
    virtual void Reset();

    // Declare a method to change dimensionality.
    virtual void ResetDimensionality(unsigned long NewDimensionality) override;

private:
    // store wrapped generator.
    Wrapper<RandomBase> InnerGenerator_;

    // store boolean determinin whether next call is off or even (antithetic).
    bool OddEven_;

    // store variates in the antithetic pair.
    std::vector<double> NextVariates_;
};