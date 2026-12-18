// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#pragma once

#include "base/serialiser.h"

// Forward Declarations
class AtomBase;

// Bond
template <class AtomClass> class Bond
{
    public:
    Bond(AtomClass *i = nullptr, AtomClass *j = nullptr) : i_(i), j_(j) {}
    virtual ~Bond() = default;

    protected:
    AtomClass *i_{nullptr}, *j_{nullptr};

    public:
    // Set the involved atoms
    void set(AtomClass *i, AtomClass *j)
    {
        i_ = i;
        j_ = j;
    }
    // Return the involved atoms
    AtomClass *i() const { return i_; }
    AtomClass *j() const { return j_; }
    // Return the 'other' atom
    AtomClass *partner(const AtomBase *atom) const { return (atom == i_ ? j_ : i_); }
    // Return whether the bond's atoms match those provided
    bool isBetween(const AtomBase *i, const AtomBase *j) const { return (i == i_ && j == j_) || (i == j_ && j == i_); }

    /*
     * Serialisation
     */
    public:
    // Express as a serialisable value
    void serialise(std::string tag, SerialisedValue &destination) const
    {
        Serialiser::put(i_->index(), "i", destination[tag]);
        Serialiser::put(j_->index(), "j", destination[tag]);
    }
    // Read values from a serialisable value
    void deserialise(const SerialisedValue &origin)
    {
        throw(std::runtime_error("Can't call Bond::deserialise() directly - handle in a parent function.\n"));
    }
};
