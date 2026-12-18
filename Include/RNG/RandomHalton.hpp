#pragma once

#include "RandomBase.hpp"
#include <vector>

// RandomHalton is a low-discrepancy sequence generator
// Unlike pseudo-random generators, it fills each coordinate using a deterministic
// radical-inverse construction, which can improve convergence in quasi-Monte Carlo studies
class RandomHalton : public RandomBase
{
public:
    // Seed here acts like a starting index in the Halton sequence rather than a true random seed
    RandomHalton(unsigned long Dimensionality, unsigned long Seed = 1);

    virtual RandomBase* clone() const override;
    virtual void GetUniforms(std::vector<double>& Variates) override;
    virtual void Skip(unsigned long numberOfPaths) override;
    virtual void Reset() override;
    virtual void ResetDimensionality(unsigned long NewDimensionality) override;

private:
    // Build the first "count" prime numbers. Each dimension of the Halton sequence
    // uses a different prime base
    static std::vector<unsigned long> GeneratePrimeBases(unsigned long count);

    // Compute the radical-inverse value of "index" in a given base
    // This mirrors the digits of the index across the decimal point in that base
    static double RadicalInverse(unsigned long index, unsigned long base);

    // Remember where the sequence started so Reset() can return to the same point
    unsigned long InitialSeed_;

    // Current index in the Halton sequence; increases once per generated path
    unsigned long CurrentIndex_;

    // One prime base per dimension
    std::vector<unsigned long> Bases_;
};
