// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "classes/braggReflection.h"
#include "base/serialiserLibrary.h"

BraggReflectionVector::BraggReflectionVector(const BraggReflectionVector &other) : reflections_(other.reflections_) {}

// Return reflections vector
std::vector<BraggReflection> &BraggReflectionVector::values() { return reflections_; }

// Addition in place operator
void BraggReflectionVector::operator+=(const BraggReflectionVector &other)
{
    if (reflections_.empty())
        (*this) = other;
    else
        for (auto i = 0; i < values().size(); ++i)
            (*this)[i] += other[i];
}

// Multiplication operator
BraggReflectionVector BraggReflectionVector::operator*(double factor)
{
    BraggReflectionVector v(*this);
    for (auto i = 0; i < values().size(); ++i)
        v[i] *= factor;

    return v;
}

// Index operator
BraggReflection &BraggReflectionVector::operator[](int i) { return reflections_[i]; }
const BraggReflection &BraggReflectionVector::operator[](int i) const { return reflections_[i]; }

// Express as a serialisable value
void BraggReflectionVector::serialise(std::string tag, SerialisedValue &target) const
{
    Serialisable::serialiseOnto(reflections_, tag, target);
}

// Read values from a serialisable value
void BraggReflectionVector::deserialise(const SerialisedValue &node)
{
    reflections_.clear();
    return Deserialisable::vector(node,
                                  [&](const auto &value)
                                  {
                                      auto &reflection = reflections_.emplace_back();
                                      reflection.deserialise(value);
                                  });
}

BraggReflection::BraggReflection() {}

void BraggReflection::operator+=(const BraggReflection &source)
{
    // If we have no intensities array, just copy the source's array
    if (intensities_.nRows() == 0)
        intensities_ = source.intensities_;
    else
        intensities_ += source.intensities_;

    // Copy other data to ensure completeness
    q_ = source.q_;
    index_ = source.index_;
    nKVectors_ = source.nKVectors_;
    hkl_ = source.hkl_;
}

void BraggReflection::operator*=(double factor) { intensities_ *= factor; }

BraggReflection BraggReflection::operator*(double factor) const
{
    auto result = *this;
    result *= factor;
    return result;
}

/*
 * Data
 */

// Initialise arrays
void BraggReflection::initialise(double q, int index, int nTypes)
{
    q_ = q;
    index_ = index;
    intensities_.initialise(nTypes, nTypes, true);
    nKVectors_ = 0;
}

// Return Q value
double BraggReflection::q() const { return q_; }

// Set index
void BraggReflection::setIndex(int index) { index_ = index; }

// Return index
int BraggReflection::index() const { return index_; }

// Reset stored intensities
void BraggReflection::reset()
{
    intensities_ = 0.0;
    nKVectors_ = 0;
}

// Add intensity between specified atomtypes
void BraggReflection::addIntensity(int typeI, int typeJ, double intensity) { intensities_[{typeI, typeJ}] += intensity; }

// Scale intensity between specified atom types by factor provided
void BraggReflection::scaleIntensity(int typeI, int typeJ, double factor)
{
    assert(typeI >= 0 && typeI < intensities_.nRows());
    assert(typeJ >= 0 && typeJ < intensities_.nColumns());

    intensities_[{typeI, typeJ}] *= factor;
}

// Return intensities array
const Array2D<double> &BraggReflection::intensities() const { return intensities_; }

// Return intensity between specified atom types for this reflection
double BraggReflection::intensity(int typeI, int typeJ) const { return intensities_[{typeI, typeJ}]; }

// Increment number of contributing k-vectors
void BraggReflection::addKVectors(int count) { nKVectors_ += count; }

// Return number of k-vectors contributing to this reflection
int BraggReflection::nKVectors() const { return nKVectors_; }

// Set Miller indices of reflection
void BraggReflection::setHKL(int h, int k, int l) { hkl_.set(h, k, l); }

// Return Miller indices of reflection
const Vector3i &BraggReflection::hkl() const { return hkl_; }

/*
 * Serialisation
 */

// Read values from a serialisable value
void BraggReflection::deserialise(const SerialisedValue &node)
{
    index_ = Deserialisable::deser<int>(node.at("index"));
    q_ = Deserialisable::deser<double>(node.at("q"));
    nKVectors_ = Deserialisable::deser<int>(node.at("nKVectors"));
    hkl_.zero();
    hkl_.deserialise(node);
}

// Express as a serialisable value
void BraggReflection::serialise(std::string tag, SerialisedValue &target) const
{
    auto &braggReflection = target[tag];

    braggReflection["index"] = index_;
    braggReflection["q"] = q_;
    braggReflection["nKVectors"] = nKVectors_;
    hkl_.serialise(tag, target);
}
