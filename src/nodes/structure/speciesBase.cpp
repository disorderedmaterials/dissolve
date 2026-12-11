// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "nodes/structure/speciesBase.h"

SpeciesBaseNode::SpeciesBaseNode(Graph *parentGraph)
    : Node(parentGraph), naturalIsotopologue_(this, "Natural"), attachedAtomListsGenerated_(false)
{
    // Outputs
    addPointerOutput<const SpeciesBaseNode>("Species", "The species object", *this);

    // State data
    // TODO DISSOLVE2
    // addStateData("Species", species_);
}

/*
 * Data
 */

// Clear Data
void SpeciesBaseNode::clear()
{
    isotopologues_.clear();

    impropers_.clear();
    torsions_.clear();
    angles_.clear();
    bonds_.clear();

    atoms_.clear();
    instances_.clear();

    atomTypes_.clear();
    commonBonds_.clear();
    commonAngles_.clear();
    commonTorsions_.clear();
    commonImpropers_.clear();
}

/*
 * Basic Information
 */

// Check set-up of Species
bool SpeciesBaseNode::checkSetUp() const
{
    auto nErrors = 0;

    // Must have at least one atom...
    if (atoms_.size() == 0)
    {
        Messenger::error("Species contains no Atoms.\n");
        return false;
    }

    /*
     * AtomTypes
     */
    for (auto &i : atoms_)
    {
        if (i.atomType() == nullptr)
        {
            Messenger::error("Atom {} ({}) of species '{}' has no associated atom type.\n", i.index(), Elements::symbol(i.Z()),
                             name_);
            ++nErrors;
        }
    }
    if (nErrors > 0)
        return false;

    /*
     * IntraMolecular Data
     */
    for (auto &i : atoms_)
    {
        if ((i.bonds().size() == 0) && (atoms_.size() > 1))
        {
            Messenger::error("SpeciesAtom {} ({}) participates in no Bonds, but is part of a multi-atom Species.\n", i.index(),
                             Elements::symbol(i.Z()));
            ++nErrors;
        }
    }
    if (nErrors > 0)
        return false;

    /*
     * Check Isotopologues
     */
    for (auto &iso : isotopologues_)
    {
        for (auto [atomType, isotope] : iso->isotopes())
        {
            if (isotope == Sears91::Isotope::Unknown)
            {
                Messenger::error("Isotopologue '{}' does not refer to an elemental Isotope for AtomType '{}'.\n", iso->name(),
                                 atomType->name());
                ++nErrors;
            }
            else if (Sears91::Z(isotope) != atomType->Z())
            {
                Messenger::error("Isotopologue '{}' does not refer to a suitable Isotope for AtomType '{}'.\n", iso->name(),
                                 atomType->name());
                ++nErrors;
            }
        }
    }

    return (nErrors == 0);
}

// Print Species information
void SpeciesBaseNode::print() const
{
    Messenger::print("  Atoms:\n");
    Messenger::print("      ID   El  Type (ID)        X             Y             Z             Q\n");
    Messenger::print("    ----------------------------------------------------------------------------\n");
    for (auto n = 0; n < nAtoms(); ++n)
    {
        auto &i = atom(n);
        Messenger::print("    {:4d}  {:3}  {:4} ({:2d})  {:12.4e}  {:12.4e}  {:12.4e}  {:12.4e}\n", n + 1,
                         Elements::symbol(i.Z()), (i.atomType() ? i.atomType()->name() : "??"),
                         (i.atomType() ? i.atomTypeIndex() : -1), i.r().x, i.r().y, i.r().z, i.q());
    }

    if (!bonds_.empty())
    {
        Messenger::print("\n  Bonds:\n");
        Messenger::print("      I     J    Form             Parameters\n");
        Messenger::print("    ---------------------------------------------------------------------------------\n");
        for (const auto &bond : bonds_)
            Messenger::print("   {:4d}  {:4d}    {}{:<12}  {}\n", bond.i()->index() + 1, bond.j()->index() + 1,
                             bond.commonTerm() ? '@' : ' ', BondFunctions::forms().keyword(bond.interactionForm()),
                             bond.interactionPotential().parametersAsString());
    }

    if (!angles_.empty())
    {
        Messenger::print("\n  Angles:\n");
        Messenger::print("      I     J     K    Form             Parameters\n");
        Messenger::print("    ---------------------------------------------------------------------------------------\n");
        for (const auto &angle : angles_)
            Messenger::print("   {:4d}  {:4d}  {:4d}    {}{:<12}  {}\n", angle.i()->index() + 1, angle.j()->index() + 1,
                             angle.k()->index() + 1, angle.commonTerm() ? '@' : ' ',
                             AngleFunctions::forms().keyword(angle.interactionForm()),
                             angle.interactionPotential().parametersAsString());
    }

    if (!torsions_.empty())
    {
        Messenger::print("\n  Torsions:\n");
        Messenger::print("      I     J     K     L    Form             Parameters\n");
        Messenger::print("    ---------------------------------------------------------------------------------------------\n");
        // Loop over Torsions
        for (const auto &torsion : torsions())
            Messenger::print("   {:4d}  {:4d}  {:4d}  {:4d}    {}{:<12}  {}\n", torsion.i()->index() + 1,
                             torsion.j()->index() + 1, torsion.k()->index() + 1, torsion.l()->index() + 1,
                             torsion.commonTerm() ? '@' : ' ', TorsionFunctions::forms().keyword(torsion.interactionForm()),
                             torsion.interactionPotential().parametersAsString());
    }

    if (!impropers_.empty())
    {
        Messenger::print("\n  Impropers:\n");
        Messenger::print("      I     J     K     L    Form             Parameters\n");
        Messenger::print("    ---------------------------------------------------------------------------------------------\n");
        // Loop over Impropers
        for (auto &improper : impropers())
            Messenger::print("   {:4d}  {:4d}  {:4d}  {:4d}    {}{:<12}  {}\n", improper.i()->index() + 1,
                             improper.j()->index() + 1, improper.k()->index() + 1, improper.l()->index() + 1,
                             improper.commonTerm() ? '@' : ' ', TorsionFunctions::forms().keyword(improper.interactionForm()),
                             improper.interactionPotential().parametersAsString());
    }
}

/*
 * Serialisation
 */

// Express as a serialisable value
void SpeciesBaseNode::serialise(std::string tag, SerialisedValue &target) const
{
    auto &result = target[tag];
    result["name"] = name_;

    Serialiser::put(atomTypes_, "atomTypes", result);
    Serialiser::put(atoms_, "atoms", result);
    Serialiser::put(commonBonds_, "commonBonds", result);
    Serialiser::put(bonds_, "bonds", result);
    Serialiser::put(commonAngles_, "commonAngles", result);
    Serialiser::put(angles_, "angles", result);
    Serialiser::put(commonTorsions_, "commonTorsions", result);
    Serialiser::put(torsions_, "torsions", result);
    Serialiser::put(commonImpropers_, "commonImpropers", result);
    Serialiser::put(impropers_, "impropers", result);
    Serialiser::put(isotopologues_, "isotopologues", result);
    Serialiser::put(sites_, "sites", result);
    Serialiser::put(box_, "box", result);
    Serialiser::put(instances_, "instances", result);
}

// Read values from a serialisable value
void SpeciesBaseNode::deserialise(const SerialisedValue &source)
{
    Deserialiser::get(name_, {"name", source});

    Deserialiser::maybe(atomTypes_, {"atomTypes", source});

    Deserialiser::maybe(commonBonds_, {"commonBonds", source});
    Deserialiser::maybe(commonAngles_, {"commonAngles", source});
    Deserialiser::maybe(commonTorsions_, {"commonTorsions", source});
    Deserialiser::maybe(commonImpropers_, {"commonImpropers", source});

    Deserialiser::get(atoms_, {"atoms", source}, this);

    Deserialiser::maybe(bonds_, {"bonds", source}, this, nullptr, nullptr);
    Deserialiser::maybe(angles_, {"angles", source}, this, nullptr, nullptr, nullptr);
    Deserialiser::maybe(torsions_, {"torsions", source}, this, nullptr, nullptr, nullptr, nullptr);
    Deserialiser::maybe(impropers_, {"impropers", source}, this, nullptr, nullptr, nullptr, nullptr);

    // We must finalise the intramolecular data before we attempt to add sites as Fragment sites need the bond connectivity
    finaliseIntramolecularData(false);

    Deserialiser::maybe(isotopologues_, {"isotopologues", source}, this);

    Deserialiser::maybe(sites_, {"sites", source}, this);

    Deserialiser::maybe(box_, {"box", source});

    Deserialiser::maybe(instances_, {"instances", source});

    // Always update type indexing after deserialisation
    updateTypeIndexing();
}
