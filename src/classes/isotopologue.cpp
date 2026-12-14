// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "classes/isotopologue.h"
#include "classes/atomType.h"
#include "data/isotopes.h"
#include "nodes/structure/speciesBase.h"

Isotopologue::Isotopologue(const SpeciesBaseNode *parent, std::string name) : parent_(parent), name_(name) {}

/*
 * Basic Information
 */

// Return parent Species
const SpeciesBaseNode *Isotopologue::parent() const { return parent_; }

// Set name of Isotopologue
void Isotopologue::setName(std::string_view name) { name_ = DissolveSys::niceName(name); }

// Return name of Isotopologue
std::string_view Isotopologue::name() const { return name_; }

/*
 * Isotope Definition
 */

// UpdateUpdate current AtomType/Isotopes against parent Species
void Isotopologue::update()
{
    // Prune any types in our list that are not used in the parent species
    const auto &atomTypes = parent_->atomTypePopulations();
    isotopes_.erase([&atomTypes](auto value) { return !atomTypes.contains(value); });

    // Add in any used atom types that are not currently in the list
    for (const auto &atomType : std::views::keys(atomTypes))
    {
        if (!isotopes_.contains(atomType))
            isotopes_.set(atomType, Sears91::naturalIsotope(atomType->Z()));
    }
}

// Set Isotope associated to AtomType
void Isotopologue::setAtomTypeIsotope(const AtomType *atomType, Sears91::Isotope isotope)
{
    assert(atomType);

    isotopes_.set(atomType, isotope);
}

// Return Isotope for specified AtomType
Sears91::Isotope Isotopologue::atomTypeIsotope(const AtomType *atomType) const
{
    return isotopes_.contains(atomType) ? isotopes_.value(atomType) : Sears91::naturalIsotope(atomType->Z());
}

// Return AtomType/Isotope pairs list
KeyedVector<const AtomType *, Sears91::Isotope> &Isotopologue::isotopes() { return isotopes_; }
const KeyedVector<const AtomType *, Sears91::Isotope> &Isotopologue::isotopes() const { return isotopes_; }

/*
 * Serialisation
 */

// Express as a serialisable value
void Isotopologue::serialise(std::string tag, SerialisedValue &destination) const
{
    Serialiser::put(name_, "name", destination[tag]);
    Serialiser::put(isotopes_, "isotopes", destination[tag],
                    [](const auto &atomType) { return std::string(atomType->name()); });
}

// Read values from a serialisable value
void Isotopologue::deserialise(const SerialisedValue &origin)
{
    Serialiser::get(name_, {"name", origin});

    Serialiser::get(isotopes_, {"isotopes", origin},
                    [this](const auto &atomTypeName) { return parent_->findAtomType(atomTypeName); });
}
