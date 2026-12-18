// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "nodes/structure/configuration.h"
#include "kernels/energy.h"
#include "nodes/dissolve.h"
#include "nodes/structure/speciesBase.h"
#include <algorithm>

ConfigurationNode::ConfigurationNode(Graph *parentGraph) : Node(parentGraph)
{
    // Outputs
    addPointerOutput<ConfigurationNode>("Configuration", "Configuration object", *this);

    // State
    // Owing to the complexity / size of the configuration data we pass ourself as the state data and define a put()/get()
    // specifically for our type which redirects to internal toState() and fromState() functions.
    addStateData("configuration", *this);

    clear();
}

/*
 * Definition
 */

// Return type of the node
std::string_view ConfigurationNode::type() const { return "Configuration"; }

// Return short summary of the node's purpose
std::string_view ConfigurationNode::summary() const { return "A Configuration."; }

/*
 * Content
 */

// Add new Atom to Configuration, with Molecule parent specified
ConfigurationAtom &ConfigurationNode::addAtom(const SpeciesAtom *sourceAtom, const std::shared_ptr<Molecule> &molecule,
                                              Vector3 r)
{
    // Create new Atom object and set its source pointer
    auto &newAtom = atoms_.emplace_back();
    newAtom.setSpeciesAtom(sourceAtom);

    // Register the Atom in the specified Molecule (this will also set the Molecule pointer in the Atom)
    molecule->addAtom(&newAtom);

    // Set basic data
    newAtom.set(sourceAtom->Z(), r);

    return newAtom;
}

// Clear all data
void ConfigurationNode::clear()
{
    // Clear generated content
    empty();

    // Reset size factors
    requestedSizeFactor_ = std::nullopt;
    appliedSizeFactor_ = std::nullopt;

    // Reset box / Cells
    box_ = Box({1.0, 1.0, 1.0});
    requestedCellDivisionLength_ = 7.0;
    version_.zero();

    // Reset definition
    temperature_ = 300.0;
}

// Clear contents of Configuration, leaving other definitions intact
void ConfigurationNode::empty()
{
    molecules_.clear();
    atoms_.clear();
    appliedSizeFactor_ = std::nullopt;
    speciesPopulations_.clear();
    cells_.clear();

    ++version_;
    typeIndicesValid_ = false;
}

// Set configuration temperature
void ConfigurationNode::setTemperature(double t) { temperature_ = t; }

// Return configuration temperature
double ConfigurationNode::temperature() const { return temperature_; }

// Return Species populations within the Configuration
const KeyedVector<const SpeciesBaseNode *, int> &ConfigurationNode::speciesPopulations() const { return speciesPopulations_; }

// Return atom type populations for this Configuration
KeyedVector<const AtomType *, int> ConfigurationNode::atomTypePopulations() const
{
    KeyedVector<const AtomType *, int> populations;
    for (const auto &[sp, speciesPopulation] : speciesPopulations_)
    {
        for (const auto &[atomType, atomPopulation] : sp->atomTypePopulations())
            populations[atomType] += speciesPopulation * atomPopulation;
    }
    return populations;
}

// Return atom type index map
std::map<const AtomType *, int> ConfigurationNode::atomTypeIndexMap() const
{
    auto populations = atomTypePopulations();

    std::map<const AtomType *, int> typeMap;
    for (auto n = 0; n < populations.size(); ++n)
        typeMap[populations.key(n)] = n;

    return typeMap;
}

// Return used atom type vector
std::vector<const AtomType *> ConfigurationNode::atomTypeVector() const
{
    auto populations = atomTypePopulations();
    std::vector<const AtomType *> result(populations.size());
    std::transform(populations.vector().begin(), populations.vector().end(), result.begin(),
                   [](const auto &pop) { return pop.first; });
    return result;
}

// Search for AtomType by name
std::shared_ptr<const AtomType> ConfigurationNode::findAtomType(std::string_view name) const
{
    const auto &atomTypes = atomTypeVector();
    auto it = std::find_if(atomTypes.begin(), atomTypes.end(),
                           [&name](const auto &at) { return DissolveSys::sameString(at->name(), name); });
    if (it == atomTypeVector().end())
        return nullptr;
    return std::shared_ptr<const AtomType>(*it);
}

// Return the total charge of the Configuration
double ConfigurationNode::totalCharge(bool ppIncludeCoulomb) const
{
    return std::accumulate(speciesPopulations_.begin(), speciesPopulations_.end(), 0.0, [&](const auto &acc, auto &spPop)
                           { return acc + spPop.first->totalCharge(ppIncludeCoulomb) * spPop.second; });
}

// Return the total atomic mass present in the Configuration
double ConfigurationNode::atomicMass() const
{
    auto mass = 0.0;

    // Get total molar mass in configuration
    for (const auto &[sp, population] : speciesPopulations_)
        mass += sp->mass() * population;

    // Convert to absolute mass
    return mass / DissolveMath::Avogadro;
}

// Return the atomic density of the Configuration
std::optional<double> ConfigurationNode::atomicDensity() const
{
    if (nAtoms() == 0)
        return {};

    return nAtoms(AtomConstants::Presence::Physical) / box_.volume();
}

// Return the chemical density (g/cm3) of the Configuration
std::optional<double> ConfigurationNode::chemicalDensity() const
{
    if (nAtoms() == 0)
        return {};

    return atomicMass() / (box_.volume() / 1.0E24);
}

// Return version (atomic positions and composition)
int ConfigurationNode::version() const { return version_; }

// Increment version of current contents
void ConfigurationNode::notifyAtomicPositionsChanged() { ++version_; }

// Add Molecule to Configuration based on the supplied Species
std::shared_ptr<Molecule> ConfigurationNode::addMolecule(const SpeciesBaseNode *sp)
{
    // Create the new Molecule object and set its Species pointer
    auto newMolecule = std::make_shared<Molecule>();
    newMolecule->setArrayIndex(molecules_.size());
    molecules_.push_back(newMolecule);
    newMolecule->setSpecies(sp);

    // Update the relevant Species population
    ++speciesPopulations_[sp];

    // Add Atoms from Species to the Molecule
    for (auto n = 0; n < sp->nAtoms(); ++n)
        addAtom(&sp->atom(n), newMolecule, sp->atom(n).r());

    typeIndicesValid_ = false;

    return newMolecule;
}

// Copy molecule
std::shared_ptr<Molecule> ConfigurationNode::copyMolecule(const Molecule &sourceMolecule)
{
    auto newMolecule = std::make_shared<Molecule>();
    newMolecule->setArrayIndex(molecules_.size());
    molecules_.push_back(newMolecule);
    auto *sp = sourceMolecule.species();
    newMolecule->setSpecies(sp);

    // Update the relevant Species population
    ++speciesPopulations_[sp];

    // Copy the source molecule's coordinates
    for (const auto *atom : sourceMolecule.atoms())
        addAtom(atom->speciesAtom(), newMolecule, atom->r());

    typeIndicesValid_ = false;

    return newMolecule;
}

// Remove all Molecules of the target Species from the Configuration
void ConfigurationNode::removeMolecules(const SpeciesBaseNode *sp)
{
    molecules_.erase(std::remove_if(molecules_.begin(), molecules_.end(),
                                    [&, sp](auto &mol)
                                    {
                                        if (mol->species() == sp)
                                        {
                                            auto offset = mol->globalAtomOffset();
                                            for (auto i = 0; i < mol->nAtoms(); ++i)
                                                atoms_[offset + i].setMolecule(nullptr);
                                            --speciesPopulations_[mol->species()];
                                            return true;
                                        }
                                        else
                                            return false;
                                    }),
                     molecules_.end());

    // Now remove any atoms which have no molecule parent
    atoms_.erase(std::remove_if(atoms_.begin(), atoms_.end(), [](const auto &atom) { return !atom.molecule(); }), atoms_.end());

    typeIndicesValid_ = false;

    updateObjectRelationships();
}

// Remove specified Molecules from the Configuration
void ConfigurationNode::removeMolecules(const std::vector<std::shared_ptr<Molecule>> &molecules)
{
    molecules_.erase(std::remove_if(molecules_.begin(), molecules_.end(),
                                    [&, molecules](const auto &mol)
                                    {
                                        if (std::find(molecules.begin(), molecules.end(), mol) != molecules.end())
                                        {
                                            auto offset = mol->globalAtomOffset();
                                            for (auto i = 0; i < mol->nAtoms(); ++i)
                                                atoms_[offset + i].setMolecule(nullptr);
                                            --speciesPopulations_[mol->species()];
                                            return true;
                                        }
                                        else
                                            return false;
                                    }),
                     molecules_.end());

    // Now remove any atoms which have no molecule parent
    atoms_.erase(std::remove_if(atoms_.begin(), atoms_.end(), [](const auto &atom) { return !atom.molecule(); }), atoms_.end());

    typeIndicesValid_ = false;

    updateObjectRelationships();
}

// Return number of Molecules in Configuration
int ConfigurationNode::nMolecules() const { return molecules_.size(); }

// Return Molecule vector
std::vector<std::shared_ptr<Molecule>> &ConfigurationNode::molecules() { return molecules_; }
const std::vector<std::shared_ptr<Molecule>> &ConfigurationNode::molecules() const { return molecules_; }

// Return nth Molecule
std::shared_ptr<Molecule> ConfigurationNode::molecule(int n) { return molecules_[n]; }

// Return the number of atoms in the configuration (or only those with the specified presence)
int ConfigurationNode::nAtoms(AtomConstants::Presence withPresence) const
{
    if (withPresence == AtomConstants::Presence::Any)
    {
        return atoms_.size();
    }
    return std::count_if(atoms_.begin(), atoms_.end(), [withPresence](const auto &i) { return i.isPresence(withPresence); });
}

// Return Atom array
std::vector<ConfigurationAtom> &ConfigurationNode::atoms() { return atoms_; }

const std::vector<ConfigurationAtom> &ConfigurationNode::atoms() const { return atoms_; }

// Return nth atom
ConfigurationAtom &ConfigurationNode::atom(int n)
{
    assert(n >= 0 && n < atoms_.size());
    return atoms_[n];
}

// Unfold molecule coordinates
void ConfigurationNode::unFoldMolecules()
{
    for (auto &mol : molecules_)
        mol->unFold(box_);
}

// Scale contents of the box by the specified factors along each axis
void ConfigurationNode::scaleContents(Vector3 scaleFactors)
{
    // Un-fold all molecules so we can determine true centres of geometry
    unFoldMolecules();

    // For each molecule, set its new centre of geometry
    Vector3 oldCog, newCog, r;
    for (auto &mol : molecules_)
    {
        // If the related species has a periodic box, scale atom positions rather than COG position
        if (mol->species()->box().type() != Box::BoxType::None)
        {
            for (auto &i : mol->atoms())
            {
                r = i->r();
                box().toFractional(r);
                r.multiply(scaleFactors);
                box().toReal(r);
                i->setR(r);
            }
        }
        else
        {
            // First, work out the centre of geometry of the Molecule from the now un-folded coordinates
            oldCog = 0.0;
            for (const auto &i : mol->atoms())
                oldCog += i->r();
            oldCog /= mol->nAtoms();

            // Scale centre of geometry by supplied factor
            newCog = box().fold(oldCog);
            newCog.multiply(scaleFactors);

            // Can now just translate the molecule
            mol->translate(newCog - oldCog);
        }
    }

    ++version_;
}

// Return the scale factors required for the addition of atoms / mass at the specified density
Vector3 ConfigurationNode::getScaleFactors(int nAtomsToAdd, double massToAdd, double density, Units::DensityUnits densityUnits,
                                           const std::array<bool, 3> &scaleAxes, bool isBoxDensity) const
{
    // Determine volume required
    auto requiredVolume = densityUnits == Units::AtomsPerAngstromUnits
                              ? nAtomsToAdd / density
                              : (massToAdd / DissolveMath::Avogadro) / (density / 1.0E24);

    // Get current cell volume
    auto existingVolume = 0.0;
    if (isBoxDensity)
    {
        // Current box may not have the right density, so we need to work it out again to be sure
        if (densityUnits == Units::AtomsPerAngstromUnits)
            existingVolume = nAtoms() / density;
        else
            existingVolume = atomicMass() / (density / 1.0E24);
    }
    else
        existingVolume = box_.volume();

    // Account for current volume of box (if it is not empty)
    if (nAtoms() > 0)
        requiredVolume += existingVolume;

    return box_.scaleFactors(requiredVolume, scaleAxes);
}

// Update type indices per Atom
void ConfigurationNode::updateTypeIndexing()
{
    // Are we currently up-to-date
    if (typeIndicesValid_)
        return;

    // Get the atom type index map
    auto typeMap = atomTypeIndexMap();

    // Loop over atoms
    for (auto &atom : atoms_)
    {
        if (atom.isPresence(AtomConstants::Presence::Physical))
            atom.setAtomTypeIndex(typeMap[atom.speciesAtom()->atomType()]);
        else
            atom.setAtomTypeIndex(AtomConstants::TypeIndex::Ignore);
    }

    typeIndicesValid_ = true;
}

/*
 * Periodic Box and Cells
 */

// Set new box definition and recalculate cells
void ConfigurationNode::setBox(const Box &box)
{
    box_ = box;
    cells_.generate(box_, requestedCellDivisionLength_);
}

// Update cell array, and reassign atoms to cells
void ConfigurationNode::updateCells()
{
    cells_.generate(box_, requestedCellDivisionLength_);
    updateAtomLocations(true);
}

// Return Box
const Box &ConfigurationNode::box() const { return box_; }

// Scale Box lengths (and associated Cells) by specified factors
void ConfigurationNode::scaleBox(Vector3 scaleFactors)
{
    box_.scale(scaleFactors);
    cells_.scale(scaleFactors);

    ++version_;
}

// Set requested size factor for Box
void ConfigurationNode::setRequestedSizeFactor(double factor) { requestedSizeFactor_ = factor; }

// Return requested size factor for Box
std::optional<double> ConfigurationNode::requestedSizeFactor() const { return requestedSizeFactor_; }

// Return last size factor applied to Box / Cells
std::optional<double> ConfigurationNode::appliedSizeFactor() const { return appliedSizeFactor_; }

// Set requested side length for individual Cell
void ConfigurationNode::setRequestedCellDivisionLength(double a) { requestedCellDivisionLength_ = a; }

// Return requested side length for individual Cell
double ConfigurationNode::requestedCellDivisionLength() const { return requestedCellDivisionLength_; }

// Return cell array
CellArray<ConfigurationAtom> &ConfigurationNode::cells() { return cells_; }
const CellArray<ConfigurationAtom> &ConfigurationNode::cells() const { return cells_; }

// Scale Box, Cells, and Molecule geometric centres according to current size factor
void ConfigurationNode::applySizeFactor(const EnergyKernel *kernel)
{
    const auto reductionFactor = 0.95;

    auto requestedSF = requestedSizeFactor_.value_or(defaultSizeFactor_);
    auto appliedSF = appliedSizeFactor_.value_or(defaultSizeFactor_);

    while (true)
    {
        // Calculate ratio between current and applied size factors for use later on
        const auto sizeFactorRatio = requestedSF / appliedSF;

        // Check current vs applied size factors (via the ratio) - if unequal, perform scaling and set the new applied
        // size factor
        if (fabs(sizeFactorRatio - 1.0) > 1.0e-5)
        {
            Messenger::print("Requested SizeFactor for Configuration is {}, current SizeFactor is {}, so scaling "
                             "Box contents.\n",
                             requestedSF, appliedSF);

            // Scale molecule centres of geometry
            scaleContents({sizeFactorRatio, sizeFactorRatio, sizeFactorRatio});

            // Now scale the Box and its Cells
            scaleBox({sizeFactorRatio, sizeFactorRatio, sizeFactorRatio});

            // Re-assign all Atoms to Cells
            updateAtomLocations();

            // Store new size factors
            appliedSizeFactor_ = requestedSF;

            // Can now break out of the loop
            break;
        }

        /*
         * Now check the current sizeFactor or energy
         *  -- If the current sizeFactor is 1.0, break
         *  -- Otherwise, check energy - if it is negative, reduce requested size factor
         *  -- If energy is positive, don't change anything
         */
        if (fabs(requestedSF - 1.0) < 1.0e-5)
        {
            appliedSizeFactor_ = std::nullopt;
            break;
        }
        else if (kernel
                     ->totalEnergy(
                         {Kernel::ExcludeExtended, Kernel::ExcludeGeometric, Kernel::ExcludeIntraMolecularPairPotential})
                     .total() <= 0.0)
        {
            requestedSF *= reductionFactor;
            if (requestedSF < 1.0)
                requestedSF = 1.0;
            Messenger::print("Intermolecular energy is zero or negative, so reducing SizeFactor to {}\n", requestedSF);
            requestedSizeFactor_ = requestedSF;
        }
        else
        {
            Messenger::print("Intermolecular energy is positive, so SizeFactor remains at {}\n", requestedSF);
            break;
        }
    }
}

/*
 * Upkeep
 */

// Rationalise object relationships between atoms, molecules, and cells
void ConfigurationNode::updateObjectRelationships()
{
    auto offset = 0;
    for (auto &m : molecules_)
    {
        m->updateAtoms(atoms_, offset);
        offset += m->nAtoms();
    }

    // Set indixes of all atoms
    for (auto index = 0; index < atoms_.size(); ++index)
        atoms_[index].setIndex(index);

    // If we have a CellArray update the atom locations
    if (cells_.nCells() != 0)
        updateAtomLocations(true);
}

// Update Cell location of all Atoms
void ConfigurationNode::updateAtomLocations(bool clearExistingLocations)
{
    if (clearExistingLocations)
    {
        for (auto &i : atoms_)
            i.setCell(nullptr);
        cells_.clearAtoms();
    }

    for (auto &i : atoms_)
        updateAtomLocation(&i);
}

// Update Cell location of specified Atom
void ConfigurationNode::updateAtomLocation(ConfigurationAtom *i)
{
    // Fold Atom coordinates into Box
    i->setR(box_.fold(i->r()));

    // Determine new Cell position
    auto *cell = cells_.cell(i->r());

    // Need to move?
    if (cell->toBase() != i->cell())
    {
        if (i->cell())
            i->cell()->removeAtom(i);
        cell->addAtom(i);
    }
}

// Update Cell locations of atoms within the specified Molecule
void ConfigurationNode::updateAtomLocations(const std::shared_ptr<Molecule> &mol)
{
    for (auto n = 0; n < mol->nAtoms(); ++n)
        updateAtomLocation(mol->atom(n));
}

// Update Cell locations of the indexed  atoms within the specified Molecule
void ConfigurationNode::updateAtomLocations(const std::shared_ptr<Molecule> &mol, const std::vector<int> &targetAtoms)
{
    for (const auto i : targetAtoms)
        updateAtomLocation(mol->atom(i));
}

/*
 * Site Stacks
 */

// Calculate / retrieve stack of sites for specified Species / SpeciesSite
const SiteStack *ConfigurationNode::siteStack(const SpeciesSite *site)
{
    // Create or find existing stack in our list
    auto it = std::find_if(siteStacks_.begin(), siteStacks_.end(),
                           [site](const auto &stack) { return stack->speciesSite() == site; });
    if (it == siteStacks_.end())
    {
        siteStacks_.emplace_back(std::make_unique<SiteStack>());
        it = siteStacks_.end() - 1;
    }

    // Recreate the stack list
    if (!it->get()->create(this, site))
    {
        Messenger::error("Failed to create stack for site '{}' in Configuration '{}'.\n", site->name(), name());
        siteStacks_.erase(it);
        return nullptr;
    }

    return it->get();
}

/*
 * Energy
 */

// Energy stable flag
void ConfigurationNode::setEnergyStable(bool stable) { energyIsStable_ = stable; }

bool ConfigurationNode::energyIsStable() const { return energyIsStable_; }

// Energy gradient
void ConfigurationNode::setEnergyGradient(double grad) { energyGradient_ = grad; }

double ConfigurationNode::getEnergyGradient() const { return energyGradient_; }

/*
 * Processing
 */

// Perform processing
NodeConstants::ProcessResult ConfigurationNode::process() { return NodeConstants::ProcessResult::Unchanged; }

/*
 * Serialisation
 */

// Express as state data
void ConfigurationNode::toState(SerialisedValue &destination) const
{
    // Simple data
    Serialiser::put(temperature_, "temperature", destination);
    Serialiser::put(box_, "box", destination);
    Serialiser::put(appliedSizeFactor_, "appliedSizeFactor", destination);
    Serialiser::put(requestedSizeFactor_, "requestedSizeFactor", destination);
    Serialiser::put(nAtoms(), "nAtoms", destination);

    // Write sequential populations of molecules sharing the same species
    auto moleculeCount = 0;
    auto populations = SerialisedValue::array_type{};
    const SpeciesBaseNode *lastType = nullptr;
    for (const auto &molecule : molecules_)
    {
        // If the last molecule's species is not the same as this one, write an entry to the array
        if (lastType == molecule->species())
            ++moleculeCount;
        else
        {
            if (lastType)
            {
                SerialisedValue inner;
                inner["species"] = lastType->name();
                inner["count"] = moleculeCount;
                populations.push_back(inner);
            }

            moleculeCount = 1;
            lastType = molecule->species();
        }
    }

    // Add final molecule count / type
    if (moleculeCount > 0)
    {
        SerialisedValue inner;
        inner["species"] = lastType->name();
        inner["count"] = moleculeCount;
        populations.push_back(inner);
    }
    destination["molecules"] = populations;

    // Atom positions
    auto r = SerialisedValue::array_type{};
    for (auto &i : atoms_)
        r.push_back(SerialisedValue::array_type{i.r().x, i.r().y, i.r().z});
    destination["r"] = r;
}

// Read from state data
void ConfigurationNode::fromState(const SerialisedValue &origin)
{
    clear();

    Serialiser::get(temperature_, {"temperature", origin});
    Serialiser::get(box_, {"box", origin});
    Serialiser::get(appliedSizeFactor_, {"appliedSizeFactor", origin});
    Serialiser::get(requestedSizeFactor_, {"requestedSizeFactor", origin});

    // If a size fctor is applied to the box we need to un-scale it before we create the cell array
    if (appliedSizeFactor_)
        box_.scale({1.0 / *appliedSizeFactor_, 1.0 / *appliedSizeFactor_, 1.0 / *appliedSizeFactor_});
    updateCells();
    if (appliedSizeFactor_)
        scaleBox({*appliedSizeFactor_, *appliedSizeFactor_, *appliedSizeFactor_});

    // Get available species
    std::map<std::string, const SpeciesBaseNode *> speciesMap;
    for (auto sp : dissolveGraph()->findType<SpeciesBaseNode>())
        speciesMap[std::string(sp->name())] = sp;

    // Read in and create molecules
    for (auto &moleculeData : origin.at("molecules").as_array())
    {
        auto speciesName = Serialiser::extracted<std::string>({"species", moleculeData});
        auto count = Serialiser::extracted<int>({"count", moleculeData});

        // Ensure the species exists
        if (!speciesMap.contains(speciesName))
            throw(std::runtime_error(
                std::format("Species '{}' is referenced in the configuration but it does not exist.\n", speciesName)));
        auto *species = speciesMap[speciesName];

        for (auto i = 0; i < count; ++i)
            addMolecule(species);
    }

    // Read in the atom positions and write into our atoms
    std::vector<Vector3> r;
    r.reserve(Serialiser::extracted<int>({"nAtoms", origin}));
    Serialiser::get(r, {"r", origin});

    // Confirm atom array sizes
    if (r.size() != atoms_.size())
        throw(std::runtime_error(
            std::format("Created molecules didn't generate the same number of atoms ({}) as coordinates provided ({}).\n",
                        atoms_.size(), r.size())));

    // Copy over coordinates
    for (auto &&[newR, atom] : zip(r, atoms_))
        atom.setR(newR);

    // Update all relationships
    updateObjectRelationships();
}

namespace Serialiser
{
void put(const ConfigurationNode &node, std::string tag, SerialisedValue &destination)
{
    // Redirect the put() call to our custom toState() serialiser
    node.toState(destination[tag]);
}
void get(ConfigurationNode &node, const SerialisedValue &origin)
{
    // Redirect the get() call to our custom toState() deserialiser
    node.fromState(origin);
}

} // namespace Serialiser