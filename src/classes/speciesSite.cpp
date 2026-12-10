// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "speciesSite.h"
#include "base/serialiserLibrary.h"
#include "classes/site.h"
#include "classes/speciesSite.h"
#include "data/atomicMasses.h"
#include "neta/matchedGroup.h"
#include "neta/neta.h"
#include "nodes/structure/speciesBase.h"
#include "templates/algorithms.h"
#include <numeric>
#include <string_view>

SpeciesSite::SpeciesSite(const SpeciesBaseNode *parent, SiteType type)
    : parent_(parent), type_(type), originMassWeighted_(false)
{
}
SpeciesSite::SpeciesSite(const SpeciesBaseNode *parent, std::string name, SiteType type)
    : name_(name), parent_(parent), type_(type), originMassWeighted_(false)
{
}

/*
 * Basic Information
 */

// Enum of types
EnumOptions<SpeciesSite::SiteType> SpeciesSite::siteTypes()
{
    return EnumOptions<SiteType>(
        "SiteType", {{SiteType::Static, "Static"}, {SiteType::Dynamic, "Dynamic"}, {SiteType::Fragment, "Fragment"}});
}

// Set name of site
void SpeciesSite::setName(std::string_view newName) { name_ = newName; }

// Return name of site
std::string_view SpeciesSite::name() const { return name_; }

// Return species parent
const SpeciesBaseNode *SpeciesSite::parent() const { return parent_; }

// Return version
int SpeciesSite::version() const { return version_; }

/*
 * Basic Definition
 */

// Clear definition data from site
void SpeciesSite::clearDefinition()
{
    staticOriginAtoms_.clear();
    staticXAxisAtoms_.clear();
    staticYAxisAtoms_.clear();
    dynamicElements_.clear();
    dynamicAtomTypes_.clear();
    fragment_ = NETADefinition{};
    instances_.clear();

    ++version_;
}

// Set type of site
void SpeciesSite::setType(SpeciesSite::SiteType type)
{
    type_ = type;

    clearDefinition();
}

// Return type of site
SpeciesSite::SiteType SpeciesSite::type() const { return type_; }

// Return whether the site has defined axes sites
bool SpeciesSite::hasAxes() const
{
    return (type_ == SiteType::Static && !(staticXAxisAtoms_.empty() || staticYAxisAtoms_.empty())) ||
           (type_ == SiteType::Fragment && fragment_.hasAxes());
}

/*
 * Static Site Definition
 */

// Add origin atom
bool SpeciesSite::addStaticOriginAtom(const SpeciesAtom *originAtom)
{
    assert(originAtom);

    if (type_ != SpeciesSite::SiteType::Static)
        return Messenger::error("Setting origin atoms for a non-static site is not permitted.\n");

    // If the SpeciesAtom already exists in the vector, complain
    if (std::find(staticOriginAtoms_.begin(), staticOriginAtoms_.end(), originAtom) != staticOriginAtoms_.end())
        return Messenger::error("Origin atom index {} specified twice for site '{}'.\n", originAtom->index(), name_);

    staticOriginAtoms_.push_back(originAtom);

    ++version_;

    return generateInstances();
}

// Add origin atom from index
bool SpeciesSite::addStaticOriginAtom(int atomIndex)
{
    assert(parent_);

    if (type_ != SpeciesSite::SiteType::Static)
        return Messenger::error("Setting origin atoms for a non-static site is not permitted.\n");

    return addStaticOriginAtom(&parent_->atom(atomIndex));
}

// Set origin atoms
bool SpeciesSite::setStaticOriginAtoms(const std::vector<const SpeciesAtom *> &atoms)
{
    if (type_ != SpeciesSite::SiteType::Static)
        return Messenger::error("Setting origin atoms for a non-static site is not permitted.\n");

    staticOriginAtoms_.clear();

    ++version_;

    for (auto *i : atoms)
        if (!addStaticOriginAtom(i))
        {
            staticOriginAtoms_.clear();
            return false;
        }

    return generateInstances();
}

// Return origin atom vector
const std::vector<const SpeciesAtom *> &SpeciesSite::staticOriginAtoms() const { return staticOriginAtoms_; }

// Return integer array of indices from which the origin should be formed
std::vector<int> SpeciesSite::staticOriginAtomIndices() const
{
    std::vector<int> indices;
    std::transform(staticOriginAtoms_.begin(), staticOriginAtoms_.end(), std::back_inserter(indices),
                   [](auto *atom) { return atom->index(); });
    return indices;
}

// Set whether the origin should be calculated with mass-weighted positions
void SpeciesSite::setOriginMassWeighted(bool b)
{
    originMassWeighted_ = b;

    ++version_;
}

// Return whether the origin should be calculated with mass-weighted positions
bool SpeciesSite::originMassWeighted() const { return originMassWeighted_; }

// Add x-axis atom
bool SpeciesSite::addStaticXAxisAtom(const SpeciesAtom *xAxisAtom)
{
    assert(xAxisAtom);

    if (type_ != SpeciesSite::SiteType::Static)
        return Messenger::error("Setting x-axis atoms for a non-static site is not permitted.\n");

    // If the SpeciesAtom already exists in the vector, complain
    if (std::find(staticXAxisAtoms_.begin(), staticXAxisAtoms_.end(), xAxisAtom) != staticXAxisAtoms_.end())
        return Messenger::error("X-axis atom index {} specified twice for site '{}'.\n", xAxisAtom->index(), name_);

    staticXAxisAtoms_.push_back(xAxisAtom);

    ++version_;

    return generateInstances();
}

// Add x-axis atom from index
bool SpeciesSite::addStaticXAxisAtom(int atomIndex)
{
    assert(parent_);

    if (type_ != SpeciesSite::SiteType::Static)
        return Messenger::error("Setting x-axis atoms for a non-static site is not permitted.\n");

    return addStaticXAxisAtom(&parent_->atom(atomIndex));
}

// Set x-axis atoms
bool SpeciesSite::setStaticXAxisAtoms(const std::vector<const SpeciesAtom *> &atoms)
{
    if (type_ != SpeciesSite::SiteType::Static)
        return Messenger::error("Setting x-axis atoms for a non-static site is not permitted.\n");

    staticXAxisAtoms_.clear();

    ++version_;

    if (!std::all_of(atoms.begin(), atoms.end(), [&](const auto *i) { return addStaticXAxisAtom(i); }))
    {
        staticXAxisAtoms_.clear();
        return false;
    }

    return generateInstances();
}

// Return x-axis atom vector
const std::vector<const SpeciesAtom *> &SpeciesSite::staticXAxisAtoms() const { return staticXAxisAtoms_; }

// Return integer array of indices from which x-axis should be formed
std::vector<int> SpeciesSite::staticXAxisAtomIndices() const
{
    std::vector<int> indices;
    std::transform(staticXAxisAtoms_.begin(), staticXAxisAtoms_.end(), std::back_inserter(indices),
                   [](auto *atom) { return atom->index(); });
    return indices;
}

// Add y-axis atom
bool SpeciesSite::addStaticYAxisAtom(const SpeciesAtom *yAxisAtom)
{
    assert(yAxisAtom);

    if (type_ != SpeciesSite::SiteType::Static)
        return Messenger::error("Setting y-axis atoms for a non-static site is not permitted.\n");

    // If the SpeciesAtom already exists in the vector, complain
    if (std::find(staticYAxisAtoms_.begin(), staticYAxisAtoms_.end(), yAxisAtom) != staticYAxisAtoms_.end())
        return Messenger::error("Y-axis atom index {} specified twice for site '{}'.\n", yAxisAtom->index(), name_);

    staticYAxisAtoms_.push_back(yAxisAtom);

    ++version_;

    return generateInstances();
}

// Add y-axis atom from index
bool SpeciesSite::addStaticYAxisAtom(int atomIndex)
{
    assert(parent_);

    if (type_ != SpeciesSite::SiteType::Static)
        return Messenger::error("Setting y-axis atoms for a non-static site is not permitted.\n");

    return addStaticYAxisAtom(&parent_->atom(atomIndex));
}

// Set y-axis atoms
bool SpeciesSite::setStaticYAxisAtoms(const std::vector<const SpeciesAtom *> &atoms)
{
    if (type_ != SpeciesSite::SiteType::Static)
        return Messenger::error("Setting y-axis atoms for a non-static site is not permitted.\n");

    staticYAxisAtoms_.clear();

    ++version_;

    if (!std::all_of(atoms.begin(), atoms.end(), [&](const auto *i) { return addStaticYAxisAtom(i); }))
    {
        staticYAxisAtoms_.clear();
        return false;
    }

    return generateInstances();
}

// Return y-axis atom vector
const std::vector<const SpeciesAtom *> &SpeciesSite::staticYAxisAtoms() const { return staticYAxisAtoms_; }

// Return integer array of indices from which y-axis should be formed
std::vector<int> SpeciesSite::staticYAxisAtomIndices() const
{
    std::vector<int> indices;
    std::transform(staticYAxisAtoms_.begin(), staticYAxisAtoms_.end(), std::back_inserter(indices),
                   [](auto *atom) { return atom->index(); });
    return indices;
}

/*
 * Dynamic Site Definition
 */

// Add target Elements for selection as sites
bool SpeciesSite::addDynamicElement(Elements::Element el)
{
    if (type_ != SiteType::Dynamic)
        return Messenger::error("Setting element targets for a non-dynamic site is not permitted.\n");

    if (std::find(dynamicElements_.begin(), dynamicElements_.end(), el) != dynamicElements_.end())
        return Messenger::error("Element '{}' is already defined as a target for site '{}'.\n", Elements::symbol(el), name_);

    dynamicElements_.push_back(el);

    return generateInstances();
}

// Set target Elements for selection as sites
bool SpeciesSite::setDynamicElements(const std::vector<Elements::Element> &els)
{
    dynamicElements_.clear();

    return std::all_of(els.begin(), els.end(), [&](const auto el) { return addDynamicElement(el); }) && generateInstances();
}

// Return elements for selection as sites
const std::vector<Elements::Element> SpeciesSite::dynamicElements() const { return dynamicElements_; }

// Add target atom type for selection as sites
bool SpeciesSite::addDynamicAtomType(const AtomType *at)
{
    if (type_ != SiteType::Dynamic)
        return Messenger::error("Setting atom type targets for a non-dynamic site is not permitted.\n");

    if (std::find(dynamicAtomTypes_.begin(), dynamicAtomTypes_.end(), at) != dynamicAtomTypes_.end())
        return Messenger::error("Atom type '{}' is already defined as a target for site '{}'.\n", at->name(), name_);

    dynamicAtomTypes_.push_back(at);

    return generateInstances();
}

// Set target atom types for selection as sites
bool SpeciesSite::setDynamicAtomTypes(const std::vector<const AtomType *> &types)
{
    dynamicAtomTypes_.clear();

    return std::all_of(types.begin(), types.end(), [&](const auto at) { return addDynamicAtomType(at); }) &&
           generateInstances();
}

// Return atom types for selection as sites
const std::vector<const AtomType *> &SpeciesSite::dynamicAtomTypes() const { return dynamicAtomTypes_; }

// Return fragment definition
const NETADefinition &SpeciesSite::fragment() const { return fragment_; }

// Update fragment definition
bool SpeciesSite::setFragmentDefinitionString(std::string_view definitionString)
{
    instances_.clear();

    return fragment_.create(definitionString) && generateInstances();
}

// Generate unique sites
bool SpeciesSite::generateInstances()
{
    instances_.clear();

    switch (type_)
    {
        case (SiteType::Static):
        {
            std::vector<int> atomIndices;
            auto originAtomIndices = staticOriginAtomIndices();
            auto xAxisAtomIndices = staticXAxisAtomIndices();
            auto yAxisAtomIndices = staticYAxisAtomIndices();
            atomIndices.insert(atomIndices.end(), originAtomIndices.begin(), originAtomIndices.end());
            atomIndices.insert(atomIndices.end(), xAxisAtomIndices.begin(), xAxisAtomIndices.end());
            atomIndices.insert(atomIndices.end(), yAxisAtomIndices.begin(), yAxisAtomIndices.end());
            instances_.emplace_back(atomIndices, originAtomIndices, xAxisAtomIndices, yAxisAtomIndices);
            break;
        }
        case (SiteType::Dynamic):
            for (auto &i : parent_->atoms())
            {
                // Valid element or atom type?
                if ((std::find(dynamicElements_.begin(), dynamicElements_.end(), i.Z()) != dynamicElements_.end()) ||
                    std::find(dynamicAtomTypes_.begin(), dynamicAtomTypes_.end(), i.atomType()) != dynamicAtomTypes_.end())
                {
                    instances_.emplace_back(std::vector<int>{i.index()}, std::vector<int>{i.index()});
                }
            }
            break;
        case (SiteType::Fragment):
            if (!fragment_.isValid())
                return false;

            for (auto &i : parent_->atoms())
            {
                if (fragment_.matches(&i))
                {
                    // Determine the path of matched atoms - i.e. the atoms in the fragment.
                    auto matchedGroup = fragment_.matchedPath(&i);
                    const auto &matchedAtoms = matchedGroup.matched();

                    // Create vector of indices of all matched atoms
                    std::vector<int> matchedAtomIndices(matchedAtoms.size());
                    std::transform(matchedAtoms.begin(), matchedAtoms.end(), matchedAtomIndices.begin(),
                                   [](const auto &atom) { return atom->index(); });

                    // Check if the fragment we have found is unique.
                    std::sort(matchedAtomIndices.begin(), matchedAtomIndices.end());
                    if (std::find_if(instances_.begin(), instances_.end(), [&](const auto &instance)
                                     { return matchedAtomIndices == instance.allIndices(); }) != instances_.end())
                        continue;

                    // Get identifier from match and check for origin and axis definitions
                    auto identifiers = matchedGroup.identifiers();

                    // Check origin atoms, if there are none then the site is not valid
                    auto originAtoms = identifiers["origin"];
                    if (originAtoms.empty())
                        continue;

                    std::vector<int> originAtomIndices;
                    std::transform(originAtoms.begin(), originAtoms.end(), std::back_inserter(originAtomIndices),
                                   [](const auto &atom) { return atom->index(); });

                    if (hasAxes())
                    {
                        // Determine x axis atoms
                        const auto xAxisAtoms = identifiers["x"];
                        std::vector<int> xAxisAtomIndices;
                        std::transform(xAxisAtoms.begin(), xAxisAtoms.end(), std::back_inserter(xAxisAtomIndices),
                                       [](const auto &atom) { return atom->index(); });

                        // Determine y axis atoms
                        const auto yAxisAtoms = identifiers["y"];
                        std::vector<int> yAxisAtomIndices;
                        std::transform(yAxisAtoms.begin(), yAxisAtoms.end(), std::back_inserter(yAxisAtomIndices),
                                       [](const auto &atom) { return atom->index(); });

                        instances_.emplace_back(matchedAtomIndices, originAtomIndices, xAxisAtomIndices, yAxisAtomIndices);
                    }
                    else
                        instances_.emplace_back(matchedAtomIndices, originAtomIndices);
                }
            }
            break;
        default:
            return Messenger::error("Can't generate unique sites for site '{}'.", name());
    }

    return true;
}

// Return site instances
const std::vector<SpeciesSiteInstance> &SpeciesSite::instances() const { return instances_; }

/*
 * Generation
 */

// Calculate geometric centre of atoms in the given molecule
Vector3 SpeciesSite::centreOfGeometry(const std::vector<int> &indices) const
{
    const auto ref = parent_->atom(indices.front()).r();
    return std::accumulate(std::next(indices.begin()), indices.end(), ref, [&ref, this](const auto &acc, const auto idx)
                           { return acc + parent_->box().minimumImage(parent_->atom(idx).r(), ref); }) /
           indices.size();
}

// Calculate (mass-weighted) coordinate centre of atoms in the given molecule
Vector3 SpeciesSite::centreOfMass(const std::vector<int> &indices) const
{
    auto mass = AtomicMass::mass(parent_->atom(indices.front()).Z());
    const auto ref = parent_->atom(indices.front()).r();
    auto sums =
        std::accumulate(std::next(indices.begin()), indices.end(), std::pair<Vector3, double>(ref * mass, mass),
                        [&ref, this](const auto &acc, const auto idx)
                        {
                            auto mass = AtomicMass::mass(parent_->atom(idx).Z());
                            return std::pair<Vector3, double>(
                                acc.first + parent_->box().minimumImage(parent_->atom(idx).r(), ref) * mass, acc.second + mass);
                        });
    return sums.first / sums.second;
}

// Create and return site description from parent Species
std::vector<std::shared_ptr<Site>> SpeciesSite::createFromParent() const
{
    std::vector<std::shared_ptr<Site>> sites;

    auto index = 0;
    for (const auto &instance : instances_)
    {
        // Determine origin
        auto origin = originMassWeighted_ ? centreOfMass(instance.originIndices()) : centreOfGeometry(instance.originIndices());

        if (hasAxes())
        {
            // Get vector from site origin to x-axis reference point and normalise it
            auto x = parent_->box().minimumVector(origin, centreOfGeometry(instance.xAxisIndices()));
            x.normalise();

            // Get vector from site origin to y-axis reference point, normalise it, and orthogonalise
            auto y = parent_->box().minimumVector(origin, centreOfGeometry(instance.yAxisIndices()));
            y.orthogonalise(x);
            y.normalise();

            sites.push_back(std::make_shared<Site>(this, index, nullptr, Matrix3(x, y, x * y), origin));
        }
        else
            sites.push_back(std::make_shared<Site>(this, index, nullptr, origin));

        ++index;
    }
    return sites;
}

/*
 * Serialisation
 */

// Express as a serialisable value
void SpeciesSite::serialise(std::string tag, SerialisedValue &target) const
{
    auto &site = target[tag];
    Serialiser::put(name_, "name", site);
    Serialiser::put(type_, "type", site);
    Serialiser::put(originMassWeighted_, "originMassWeighted", site);

    switch (type_)
    {
        case SiteType::Dynamic:
            Serialiser::put(dynamicElements_, "elements", site, [&](const auto Z) { return Elements::symbol(Z); });
            break;
        case SiteType::Fragment:
            site["description"] = fragment_.definitionString();
            break;
        case SiteType::Static:
            Serialiser::put(staticOriginAtoms_, "originAtoms", site, [](const auto &item) { return item->index(); });
            Serialiser::put(staticXAxisAtoms_, "xAxisAtoms", site, [](const auto &item) { return item->index(); });
            Serialiser::put(staticYAxisAtoms_, "yAxisAtoms", site, [](const auto &item) { return item->index(); });
            Serialiser::put(dynamicElements_, "elements", site, [](const auto &item) { return Elements::symbol(item); });
            Serialiser::put(dynamicAtomTypes_, "atomTypes", site, [](const auto &item) { return item->name(); });
            break;
    }
}

// Read values from a serialisable value
void SpeciesSite::deserialise(const SerialisedValue &source)
{
    Deserialiser::get(name_, {source, "name"});

    Deserialiser::get(type_, {source, "type"});

    std::vector<int> indices;
    std::vector<std::string> names;
    switch (type_)
    {
        case SiteType::Static:
            Deserialiser::maybe(indices, {source, "originAtoms"});
            for (auto index : indices)
                addStaticOriginAtom(index);
            Deserialiser::maybe(indices, {source, "xAxisAtoms"});
            for (auto index : indices)
                addStaticXAxisAtom(index);
            Deserialiser::maybe(indices, {source, "yAxisAtoms"});
            for (auto index : indices)
                addStaticYAxisAtom(index);
            Deserialiser::maybe(names, {source, "elements"});
            for (auto name : names)
                addDynamicElement(Elements::element(name));
            Deserialiser::maybe(names, {source, "atomTypes"});
            for (auto name : names)
                addDynamicAtomType(parent_->findAtomType(name));
            break;
        case SiteType::Fragment:
            fragment_.create(Deserialiser::extracted<std::string>(source.at("description")));
            break;
        case SiteType::Dynamic:
            Deserialiser::get(names, {source, "elements"});
            for (auto name : names)
                addDynamicElement(Elements::element(name));
            break;
    }

    Deserialiser::get(originMassWeighted_, {source, "originMassWeighted"});

    generateInstances();
}

// TOML Conversion
namespace Serialiser
{
void put(SpeciesSite::SiteType siteType, std::string tag, SerialisedValue &target)
{
    target[tag] = SpeciesSite::siteTypes().keyword(siteType).data();
}
}; // namespace Serialiser

namespace Deserialiser
{
void get(SpeciesSite::SiteType &siteType, const SerialisedValueRef &source)
{
    siteType = SpeciesSite::siteTypes().enumeration(Deserialiser::extracted<std::string>(source.node()));
}
} // namespace Deserialiser