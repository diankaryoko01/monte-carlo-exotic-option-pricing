#include "../../Include/RNG/RandomParkMiller.hpp"

// Constructor of the class; input Seed.
ParkMiller::ParkMiller(long Seed) : Seed_(Seed)
{
    // ensure it is not 0 everywhere
    if (Seed_ == 0)
        Seed_ = 1;
}

// Set a new seed.
void ParkMiller::SetSeed(long Seed)
{
    Seed_ = Seed;
    // ensure it is not 0 everywhere.
    if (Seed_ == 0)
        Seed_ = 1;
}

// Static method : maximum possible output.
unsigned long ParkMiller::Max()
{
    // range (0,m), max integer m-1
    return m - 1;
}

// Static method : minimum possible output.
unsigned long ParkMiller::Min()
{
    // range (0,m), min integer 1
    return 1;
}

// Main method of the Park Miller generator.
// Seed <- a * Seed (mod m).
long ParkMiller::GetOneRandomInteger()
{

    long k = Seed_ / q;

    Seed_ = a * (Seed_ - k * q) - r * k;

    // ensure Min() <= Seed <= Max().
    if (Seed_ < 0)
        Seed_ += m;

    return Seed_;
}

// Constructor for RandomParkMiller.
// Inputs Dimensionality and Seed, inherits from RandomBase.
RandomParkMiller::RandomParkMiller(unsigned long Dimensionality, unsigned long Seed)
    : RandomBase(Dimensionality),

      // Private member of type ParkMiller.
      InnerGenerator_(static_cast<long>(Seed)),

      InitialSeed_(Seed),

      // Reduce computing 1/m to convert integer outputs to U(0,1) : U = X / m.
      Reciprocal_(1.0 / (1.0 + static_cast<double>(ParkMiller::Max())))
{
}

// Return pointer to RandomBase.
RandomBase *RandomParkMiller::clone() const
{
    return new RandomParkMiller(*this);
}

// Method to fill vector with U(0,1).
void RandomParkMiller::GetUniforms(std::vector<double> &Variates)
{

    // Loop over coordinates.
    for (unsigned long j = 0; j < GetDimensionality(); ++j)
        // Assign U = X / m, where X is output of ParkMiller.
        Variates[j] = InnerGenerator_.GetOneRandomInteger() * Reciprocal_;
}

// Method that advances generator.
void RandomParkMiller::Skip(unsigned long numberOfPaths)
{
    std::vector<double> tmp(GetDimensionality());

    // Loop over paths to skip.
    for (unsigned long j = 0; j < numberOfPaths; ++j)
        // For each skipped path fill tmp with uniform vector.
        GetUniforms(tmp);
}

// Set seed method.
void RandomParkMiller::SetSeed(unsigned long Seed)
{

    // Store starting seed, so that Reset() can restore it.
    InitialSeed_ = Seed;
    // Assign the initial seed to ParkMiller.
    InnerGenerator_.SetSeed(static_cast<long>(Seed));
}

// Reset function.
void RandomParkMiller::Reset()
{
    // Reset seed to original s.t. random sequence restarts from the same point.
    InnerGenerator_.SetSeed(static_cast<long>(InitialSeed_));
}

// Define method for resetting dimensionality.
void RandomParkMiller::ResetDimensionality(unsigned long NewDimensionality)
{

    // Update dimensionality stored in RandomBase.
    RandomBase::ResetDimensionality(NewDimensionality);

    // Reset the generator to initial seed.
    InnerGenerator_.SetSeed(static_cast<long>(InitialSeed_));
}