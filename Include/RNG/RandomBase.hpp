// # Random Number Hierarchy

// - BASE CLASS: RandomBase.hpp
// - SUBCLASS: RandomParkMiller.hpp + RandomParkMiller.cpp
// - DECORATOR: AntiThetic (maybe)

// Interface for random number generation

// RELATIONSHIPS: 
// - ExoticBSEngine holds RandomBase: via Wrapper<RandomBase> calls GetGaussians for each path
// - Antithetic decorates RandomBase: holds pointer to RandomBase
// - RandomParkMiller inherits RandomBase

#pragma once

#include <vector>

class RandomBase {
public:

    // We define a constructor which sets Dimensionality when any RNG is created.
    RandomBase(unsigned long Dimensionality);


    // This returns Dimensionality_
    unsigned long GetDimensionality() const;


    // Pure virtual function that implements a deep copy of a generator.
    virtual RandomBase* clone() const = 0;

    // Pure virtual function that fills Variates with uniform draws. 
    virtual void GetUniforms(std::vector<double>& Variates) = 0;

    // Transforms the uniform draws into Gaussians.
    virtual void GetGaussians(std::vector<double>& Variates);

    // Updates Dimensionality_.
    virtual void ResetDimensionality(unsigned long NewDimensionality);

    // Advance the generator by numberOfPaths without storing results.
    virtual void Skip(unsigned long numberOfPaths);

    // Reset the generator back to its initial seed.
    virtual void Reset();

    // Destructor.
    virtual ~RandomBase() {}

protected:
    // Stores the number of timesteps. 
    unsigned long Dimensionality_;

};

