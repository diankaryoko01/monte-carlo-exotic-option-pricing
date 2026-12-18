// Reference: Chapter 5 and Chapter 13 of Joshi

#pragma once

template <class T> // generic, so we can use it for Wrapper<PathDependent>, Wrapper<StatisticsMC>, etc.
class Wrapper 
{
    public:
        // Creates an empty wrapper if no object is given
        Wrapper()
            : DataPtr(nullptr)
        {
        }

        // Store a copy of the given object using clone()
        Wrapper(const T& inner)
            : DataPtr(inner.clone())
        {
        }

        // If the argument is already a pointer, just take it and store it
        Wrapper(T* DataPtr_)
            : DataPtr(DataPtr_)
        {
        }

        // Delete the object inside when the wrapper is destroyed 
        ~Wrapper()
        {
            if (DataPtr != nullptr)
                delete DataPtr;
        }

        // Needed, so we do not just copy the pointer address, but instead make a fresh copy of the object inside
        Wrapper(const Wrapper<T>& original)
        {
            if (original.DataPtr != nullptr)
                DataPtr = original.DataPtr->clone();
            else
                DataPtr = nullptr;
        }

        // Basically replacing old content with new content
        Wrapper<T>& operator=(const Wrapper<T>& original)
        {
            if (this != &original)
            {
                T* newPtr = (original.DataPtr != nullptr) // Make a new clone first
                                ? original.DataPtr->clone()
                                : nullptr;

                if (DataPtr != nullptr) // Delete old object
                    delete DataPtr;

                DataPtr = newPtr; // Store the new copy
            }

            return *this;
        }

        // To access the object inside the wrapper
        T& operator*()
        {
            return *DataPtr;
        }

        const T& operator*() const
        {
            return *DataPtr;
        }

        // To make the wrapper behave like a normal pointer
        const T* operator->() const
        {
            return DataPtr;
        }

        T* operator->()
        {
            return DataPtr;
        }

    private:
        T* DataPtr;
};