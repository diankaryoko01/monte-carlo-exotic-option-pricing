// # Random Number Hierarchy

// - BASE CLASS: RandomBase.hpp
// - SUBCLASS: RandomParkMiller.hpp + RandomParkMiller.cpp
// - DECORATOR: AntiThetic (maybe)

// Park-miller lcg

// RELATIONSHIPS: 
// - RandomParkMiller inherits RandomBase

#pragma once

#include "RandomBase.hpp"
#include <vector>


class ParkMiller {
    public:
        explicit ParkMiller(long Seed = 1);

        long GetOneRandomInteger();

        void SetSeed(long Seed);

        static unsigned long Max();
        static unsigned long Min();

    private:
        long Seed_;

        static const long a = 16807;
        static const long m = 2147483647;
        static const long q = 127773;
        static const long r = 2836;
};


class RandomParkMiller : public RandomBase {
    public:

        RandomParkMiller(unsigned long Dimensionality, unsigned long Seed = 1);

        virtual RandomBase* clone() const override;

        virtual void GetUniforms(std::vector<double>& Variates) override;

        virtual void Skip(unsigned long numberOfPaths);

        virtual void SetSeed(unsigned long Seed);

        virtual void Reset();

        virtual void ResetDimensionality(unsigned long NewDimensionality) override;
    
    private:

        ParkMiller InnerGenerator_;
        unsigned long InitialSeed_;
        double Reciprocal_;
};