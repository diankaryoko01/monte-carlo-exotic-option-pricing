#include "../../../Include/RNG/VarianceReduction/AntiThetic.hpp"

// Define constructor : takes wrapped generator to build an antithetic generator on, boolean determining whether we generate new variates or their antithetic pair, initialise vector for antithetic pairs.
AntiThetic::AntiThetic(const Wrapper<RandomBase> &InnerGenerator)
    : RandomBase(*InnerGenerator),
      InnerGenerator_(InnerGenerator),
      OddEven_(true),
      NextVariates_(InnerGenerator->GetDimensionality()) {}

// Define clone method that copies current AntiThetic.
RandomBase *AntiThetic::clone() const
{
    return new AntiThetic(*this);
}

// Fill Variates with U ~ U(0,1) and 1-U ~ U(0,1).
void AntiThetic::GetUniforms(std::vector<double> &Variates)
{

    // if true, generate fresh U(0,1).
    if (OddEven_)
    {

        InnerGenerator_->GetUniforms(Variates);

        // Compute antithetic pair.
        for (unsigned long i = 0; i < GetDimensionality(); ++i)
            NextVariates_[i] = 1.0 - Variates[i];

        // flip the state.
        OddEven_ = false;
    }
    else
    {

        // copy stored antithetic pairs into Variates.
        Variates = NextVariates_;

        // flip the state.
        OddEven_ = true;
    }
}

// Define method to skip some generated paths.
void AntiThetic::Skip(unsigned long numberOfPaths)
{

    if (numberOfPaths == 0)
        return;

    // If we're in the middle of generated an antithetic pair, flip state.
    if (!OddEven_)
    {
        OddEven_ = true;
        --numberOfPaths;
    }

    InnerGenerator_->Skip(numberOfPaths / 2);

    // If we have an odd number of paths left, create a temp vector to hold skipped variates
    if (numberOfPaths % 2)
    {
        std::vector<double> tmp(GetDimensionality());
        GetUniforms(tmp);
    }
}

// Define reset function.
void AntiThetic::Reset()
{
    InnerGenerator_->Reset();
    OddEven_ = true;
}

// Define a method to skip dimensionality of generator.
void AntiThetic::ResetDimensionality(unsigned long NewDimensionality)
{
    RandomBase::ResetDimensionality(NewDimensionality);
    NextVariates_.resize(NewDimensionality);
    InnerGenerator_->ResetDimensionality(NewDimensionality);
    OddEven_ = true;
}