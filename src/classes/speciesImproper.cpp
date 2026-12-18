// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "classes/speciesImproper.h"
#include "classes/speciesAtom.h"
#include "classes/speciesTorsion.h"
#include "nodes/structure/speciesBase.h"

SpeciesImproper::SpeciesImproper() : SpeciesIntra(nullptr, TorsionFunctions::Form::None) {}

SpeciesImproper::SpeciesImproper(SpeciesBaseNode *parent) : SpeciesIntra(parent, TorsionFunctions::Form::None) {}

SpeciesImproper::SpeciesImproper(SpeciesBaseNode *parent, SpeciesAtom *i, SpeciesAtom *j, SpeciesAtom *k, SpeciesAtom *l)
    : SpeciesIntra(parent, TorsionFunctions::Form::None), i_(i), j_(j), k_(k), l_(l)
{
}

SpeciesImproper::~SpeciesImproper() = default;

/*
 * Atom Information
 */

// Return first SpeciesAtom
SpeciesAtom *SpeciesImproper::i() const { return i_; }

// Return second SpeciesAtom
SpeciesAtom *SpeciesImproper::j() const { return j_; }

// Return third SpeciesAtom
SpeciesAtom *SpeciesImproper::k() const { return k_; }

// Return fourth SpeciesAtom
SpeciesAtom *SpeciesImproper::l() const { return l_; }

// Return vector of involved atoms
std::vector<const SpeciesAtom *> SpeciesImproper::atoms() const { return {i_, j_, k_, l_}; }

// Return whether Atoms in Improper match those specified
bool SpeciesImproper::matches(const SpeciesAtom *i, const SpeciesAtom *j, const SpeciesAtom *k, const SpeciesAtom *l) const
{
    if (i_ != i)
        return false;
    if (j_ == j)
        return (k_ == k && l_ == l) || (k_ == l && l_ == k);
    else if (j_ == k)
        return (k_ == j && l_ == l) || (k_ == l && l_ == j);
    else if (j_ == l)
        return (k_ == j && l_ == k) || (k_ == k && l_ == j);

    return false;
}

/*
 * Interaction Parameters
 */

// Return energy for specified angle phi (in radians)
double SpeciesImproper::energy(double phi) const
{
    return SpeciesTorsion::energy(phi, interactionForm(), interactionParameters());
}

// Return force multiplier for specified angle phi (in radians)
double SpeciesImproper::force(double phi) const
{
    return SpeciesTorsion::force(phi, interactionForm(), interactionParameters());
}

/*
 * Serialisation
 */

// Express as a serialisable value
void SpeciesImproper::serialise(std::string tag, SerialisedValue &destination) const
{
    Serialiser::put(i_->index(), "i", destination[tag]);
    Serialiser::put(j_->index(), "j", destination[tag]);
    Serialiser::put(k_->index(), "k", destination[tag]);
    Serialiser::put(l_->index(), "l", destination[tag]);

    if (commonTerm_)
        Serialiser::put(commonTerm_->name(), "common", destination[tag]);
    else
        Serialiser::put(interactionPotential_, "potential", destination[tag]);
}

// Read values from a serialisable value
void SpeciesImproper::deserialise(const SerialisedValue &origin)
{
    i_ = &parent_->atom(Serialiser::extracted<int>({"i", origin}));
    j_ = &parent_->atom(Serialiser::extracted<int>({"j", origin}));
    k_ = &parent_->atom(Serialiser::extracted<int>({"k", origin}));
    l_ = &parent_->atom(Serialiser::extracted<int>({"l", origin}));

    if (origin.contains("common"))
    {
        auto optCommon = parent_->getCommonImproper(Serialiser::extracted<std::string>({"common", origin}));
        if (optCommon)
            commonTerm_ = &optCommon->get();
    }
    else
        Serialiser::maybe(interactionPotential_, {"potential", origin});
}

// Express as a serialisable value
void CommonImproper::serialise(std::string tag, SerialisedValue &destination) const
{
    Serialiser::put(name_, "name", destination[tag]);

    Serialiser::put(interactionPotential_, "potential", destination[tag]);
}

// Read values from a serialisable value
void CommonImproper::deserialise(const SerialisedValue &origin)
{
    Serialiser::get(name_, {"name", origin});

    Serialiser::maybe(interactionPotential_, {"potential", origin});
}
