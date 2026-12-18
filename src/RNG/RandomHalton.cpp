#include "../../Include/RNG/RandomHalton.hpp"

namespace
{
    // Small helper used when building the list of prime bases for the sequence
    bool IsPrime(unsigned long candidate)
    {
        if (candidate < 2)
        {
            return false;
        }

        for (unsigned long divisor = 2; divisor * divisor <= candidate; ++divisor)
        {
            if (candidate % divisor == 0)
            {
                return false;
            }
        }

        return true;
    }
}

RandomHalton::RandomHalton(unsigned long Dimensionality, unsigned long Seed)
    // Seed == 0 is avoided so the sequence always starts from a meaningful positive index
    : RandomBase(Dimensionality),
      InitialSeed_(Seed == 0 ? 1 : Seed),
      CurrentIndex_(Seed == 0 ? 1 : Seed),
      Bases_(GeneratePrimeBases(Dimensionality))
{
}

RandomBase* RandomHalton::clone() const
{
    return new RandomHalton(*this);
}

void RandomHalton::GetUniforms(std::vector<double>& Variates)
{
    // Each coordinate uses the same sequence index but a different prime base
    // That creates a deterministic low-discrepancy point in many dimensions
    for (unsigned long i = 0; i < GetDimensionality(); ++i)
    {
        Variates[i] = RadicalInverse(CurrentIndex_, Bases_[i]);
    }

    // Move to the next Halton point for the next requested path
    ++CurrentIndex_;
}

void RandomHalton::Skip(unsigned long numberOfPaths)
{
    // Skipping is cheap: we simply advance the sequence index
    CurrentIndex_ += numberOfPaths;
}

void RandomHalton::Reset()
{
    // Restart the sequence from the original index supplied at construction time
    CurrentIndex_ = InitialSeed_;
}

void RandomHalton::ResetDimensionality(unsigned long NewDimensionality)
{
    // When dimensionality changes we rebuild the base list because each dimension
    // needs its own prime base
    RandomBase::ResetDimensionality(NewDimensionality);
    Bases_ = GeneratePrimeBases(NewDimensionality);
    CurrentIndex_ = InitialSeed_;
}

std::vector<unsigned long> RandomHalton::GeneratePrimeBases(unsigned long count)
{
    std::vector<unsigned long> primes;
    primes.reserve(count);

    // Start from 2 and keep collecting primes until we have one base per dimension
    unsigned long candidate = 2;
    while (primes.size() < count)
    {
        if (IsPrime(candidate))
        {
            primes.push_back(candidate);
        }

        ++candidate;
    }

    return primes;
}

double RandomHalton::RadicalInverse(unsigned long index, unsigned long base)
{
    // Example idea:
    // index digits in base b: a_k ... a_2 a_1
    // radical inverse     : 0.a_1 a_2 ... a_k in base b
    //
    // This is the core Halton transformation and is what spreads points out
    // more evenly than ordinary pseudo-random draws
    double result = 0.0;
    double factor = 1.0 / static_cast<double>(base);

    while (index > 0)
    {
        result += factor * static_cast<double>(index % base);
        index /= base;
        factor /= static_cast<double>(base);
    }

    return result;
}
