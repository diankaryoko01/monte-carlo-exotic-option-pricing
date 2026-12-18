#pragma once

#include "RandomBase.hpp"
#include <vector>
#include <random>

// RandomMersenneTwister is a RandomBase subclass that generates vectors of U(0,1) using the Mersenne Twister algorithm.
// Park Miller is an outdated legacy algorithm used as teaching material. Mersenne Twister creates higher quality RNGs, is more efficient.


class RandomMersenneTwister : public RandomBase {

    public:
        
        // Declare coinstructor.
        RandomMersenneTwister(unsigned long Dimensionality, unsigned long Seed = 1);
        
        // Declare clone method.
        virtual RandomBase* clone() const override;
        // Declare function to generate U(0,1).
        virtual void GetUniforms(std::vector<double>& Variates) override;
        // Declare a method to skip random paths.
        virtual void Skip(unsigned long numberOfPaths) override;
        // Declare function to set the seed.
        virtual void SetSeed(unsigned long Seed);
        // Declare the reset method.
        virtual void Reset() override;
        // Declare method for changing dimensionality.
        virtual void ResetDimensionality(unsigned long NewDimensionality) override;
    
    private:
        // Random number generator engine.
        std::mt19937 InnerGenerator_;
        // Store original seed.
        unsigned long InitialSeed_;
        // Convert integer outputs to floats.
        std::uniform_real_distribution<double> Distribution_;
};

