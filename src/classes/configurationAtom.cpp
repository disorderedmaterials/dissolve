// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "classes/configurationAtom.h"
#include "classes/atomType.h"
#include "classes/molecule.h"
#include "classes/speciesAtom.h"
#include <utility>

/*
 * Location
 */

// Set SpeciesAtom that this Atom represents
void ConfigurationAtom::setSpeciesAtom(const SpeciesAtom *spAtom) { speciesAtom_ = spAtom; }

// Return SpeciesAtom that this Atom represents
const SpeciesAtom *ConfigurationAtom::speciesAtom() const { return speciesAtom_; }

// Set Molecule in which this Atom exists
void ConfigurationAtom::setMolecule(std::shared_ptr<Molecule> mol) { molecule_ = std::move(mol); }

// Return Molecule in which this Atom exists
const std::shared_ptr<Molecule> &ConfigurationAtom::molecule() const { return molecule_; }

double ConfigurationAtom::q() const { return speciesAtom_->q(); }

/*
 * Intramolecular Information
 */

// Return scaling type and factors (electrostatic, van der Waals) to employ with specified Atom
AtomBase::ScaledInteractionDefinition ConfigurationAtom::scaling(const AtomBase *j) const
{
    auto jj = dynamic_cast<const ConfigurationAtom *>(j);
    assert(speciesAtom_ != nullptr);
    assert(jj != nullptr);
    assert(jj->speciesAtom() != nullptr);

    return speciesAtom_->scaling(jj->speciesAtom());
}

/*
 * Serialisation
 */

// Express as a serialisable value
void ConfigurationAtom::serialise(std::string tag, SerialisedValue &destination) const
{
    Serialiser::put(r_, "r", destination[tag]);
}

// Read values from a serialisable value
void ConfigurationAtom::deserialise(const SerialisedValue &origin) { Serialiser::get(r_, {"r", origin}); }
