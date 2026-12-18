#include "../../Include/RNG/RandomMersenneTwister.hpp"

// Constructor of the class, takes dimensionality and seed
RandomMersenneTwister::RandomMersenneTwister(unsigned long Dimensionality,
                                             unsigned long Seed)
    : RandomBase(Dimensionality),
      InnerGenerator_(static_cast<std::mt19937::result_type>(Seed)),
      InitialSeed_(Seed),
      Distribution_(0.0, 1.0) {}

// Clone method
RandomBase *RandomMersenneTwister::clone() const
{
    return new RandomMersenneTwister(*this);
}

// Fill Variates with Dimensionality U(0,1) draws
void RandomMersenneTwister::GetUniforms(std::vector<double> &Variates)
{

    // Loop over all paths to generate.
    for (unsigned long j = 0; j < GetDimensionality(); ++j)
        Variates[j] = Distribution_(InnerGenerator_);
}

// Advance the generator by numberOfPaths full draws without storing results
void RandomMersenneTwister::Skip(unsigned long numberOfPaths)
{

    std::vector<double> tmp(GetDimensionality());

    for (unsigned long j = 0; j < numberOfPaths; ++j)
        GetUniforms(tmp);
}

// Replace the current seed (and remember it so Reset() can restore it)
void RandomMersenneTwister::SetSeed(unsigned long Seed)
{

    InitialSeed_ = Seed;

    InnerGenerator_.seed(static_cast<std::mt19937::result_type>(Seed));
}

// Restart the sequence from the original seed
void RandomMersenneTwister::Reset()
{

    InnerGenerator_.seed(static_cast<std::mt19937::result_type>(InitialSeed_));
}

// Update Dimensionality and restart from the original seed
void RandomMersenneTwister::ResetDimensionality(unsigned long NewDimensionality)
{

    RandomBase::ResetDimensionality(NewDimensionality);

    InnerGenerator_.seed(static_cast<std::mt19937::result_type>(InitialSeed_));
}