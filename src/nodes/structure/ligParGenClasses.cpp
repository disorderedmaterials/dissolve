// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#define _USE_MATH_DEFINES
#include "nodes/structure/ligParGenClasses.h"
#include "base/parserLibrary.h"
#include "classes/atomType.h"
#include "data/elements.h"
#include "data/ff/xml/base.h"
#include "nodes/import/xyzStructure.h"
#include "utils/temp.h"
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <math.h>
#include <pugixml.hpp>
#include <sstream>
#include <string>

using namespace Parsers;

LigParGenParser::LigParGenParser(Structure &structure, std::shared_ptr<Forcefield> &ff) : structure_(structure), ff_(ff) {}

// Return enum option info for Charge
EnumOptions<LigParGenParser::ChargeModel> LigParGenParser::chargeModel()
{
    return EnumOptions<LigParGenParser::ChargeModel>(
        "Charge", {{LigParGenParser::CM1A, "CM1A"}, {LigParGenParser::CM1A_LBCC, "CM1A-LBCC"}});
}
EnumOptions<LigParGenParser::ChargeModel> getEnumOptions(LigParGenParser::ChargeModel)
{
    return LigParGenParser::chargeModel();
}

// Initialise the parser
bool LigParGenParser::initialise(std::string root) { return initialiseOutputDirectory() && findExe(root); }

// Initialise the node's output directory references
bool LigParGenParser::initialiseOutputDirectory()
{
    // Generate output tempdir
    const auto molName = "MOL";
    int idMatchCount = 0;
    for (const auto &id : lpgOutputDirs_)
    {
        std::size_t charLoc = id.rfind('_');
        auto item = id.substr(charLoc, 0);
        if (item == molName)
            ++idMatchCount;
    }
    auto [dirName, _] = lpgOutputDirs_.insert(std::string("dissolve_lpg_MOL_" + std::format("{}", idMatchCount)));

    if (!dir_)
        dir_.emplace(static_cast<std::filesystem::path>(Utils::TempDir{}), *dirName);

    return std::filesystem::exists(*dir_);
}

// Parse a LigParGen output XYZ structure atom
Parsers::Parser<LigParGenParser::ParsedStructureAtom> LigParGenParser::structureAtom()
{
    auto parser = maybe(spaces()) >> integer() >> spaces() >> alphanums() & spaces() >> vector3() & spaces() >> integer() &
                  spaces() >> some(integer() << maybe(inlineSpaces())) << toEndOfLine();
    return parser;
}

// Parse a LigParGen output XYZ structure block
Parsers::Parser<std::tuple<int, std::vector<LigParGenParser::ParsedStructureAtom>>> LigParGenParser::structureBlock()
{
    auto parser =
        maybe(inlineSpaces()) >> natural() << newlines() & some(structureAtom() << maybe(inlineSpaces()) << maybe(newlines()));
    return parser;
}

// Read structure from the specified input stream
bool LigParGenParser::xyzToStructure(std::istream &input)
{
    auto xyz = structureBlock().parse(input);

    if (!xyz)
        return false;
    auto &rest = std::get<1>(*xyz);
    auto &[nAtoms, atoms] = std::get<0>(*xyz);

    structure_.clear();
    for (auto &[elem, v, atomType, bondIndices] : atoms)
        structure_.addAtom(Elements::element(elem), v);
    assert(nAtoms == atoms.size());

    return true;
}

// Read structure from the specified input stream
bool LigParGenParser::setForcefield()
{
    pugi::xml_document doc;
    XmlTree tree;

    // Find the output xml file for the molecule and create a forcefield from it
    auto xmlName = "MOL.openmm.xml";
    if (!dir_->childExists(xmlName))
        throw std::runtime_error(std::format("LigParGen output file '{}' does not exist.\n", xmlName));

    const std::string xmlPathStr = (dir_->operator std::filesystem::path() / xmlName).string();
    auto xmlFilePath = (dir_->operator std::filesystem::path() / xmlName).c_str();

    doc.load_file(xmlPathStr.c_str());
    tree.resetXml();
    tree.setName("MOL");
    tree.readFile(doc.root());
    ff_ = tree.toForcefield();

    return ff_ != nullptr;
}

// Return the path to this node's LigParGen output data
const std::optional<Utils::TempDir> &LigParGenParser::dir() const { return dir_; }

// Return the path the LigParGen executable
const std::filesystem::path &LigParGenParser::exe() const { return ligParGenExe_; }

// Read structure from the XYZ file
bool LigParGenParser::setStructure()
{
    // Find the output xyz file for the molecule and create a structure from it
    auto xyzName = "MOL.tinker.xyz";
    if (!dir_->childExists(xyzName))
        throw std::runtime_error(std::format("LigParGen output file '{}' does not exist.\n", xyzName));

    const auto xyzFilePath = (dir_->operator std::filesystem::path() / xyzName).string();

    structure_.clear();

    std::ifstream infile{xyzFilePath};
    if (!infile)
        throw std::runtime_error(std::format("Couldn't open file '{}' for loading XYZ data.\n", xyzFilePath));

    auto res = xyzToStructure(infile);

    if (infile.is_open())
        infile.close();

    return res;
}

// Parse the ligpargen command
bool LigParGenParser::parse(std::string cmd)
{
    // Call LigParGen
    auto res = std::system(cmd.c_str());
    if (res != 0)
        throw std::runtime_error(std::format("Attempted to execute system call '{}' but failed.", cmd));

    // Set the structure and forcefield
    if (!setStructure() || !setForcefield())
        return false;

    dir_.reset();

    return true;
}

// Find the LigParGen executable, appending the root path to the exe if supplied, else we assume LigParGen is in the PATH
bool LigParGenParser::findExe(std::string root)
{
    // Check LigParGen can actually be called
    if (!root.empty() && std::filesystem::exists(root))
        ligParGenExe_ = std::filesystem::path(root) / ligParGenExe_;

    auto found = std::system((ligParGenExe_.string() + std::string(" --version")).data()) == 0;
    if (!found)
        throw std::runtime_error(
            std::format("Attempted to call executable '{}', but none was found.\n", ligParGenExe_.string()));
    else if (!dir_)
        throw std::runtime_error("No temporary directory for LigPargGen output was found.\n");

    return found;
}

// XML angles

XmlAngles::XmlAngles() {}

void XmlAngles::readFile(const pugi::xml_node &root)
{
    angles_.clear();

    for (auto &a : root.select_nodes("/ForceField/HarmonicAngleForce/Angle"))
    {
        angles_.emplace_back(a.node().attribute("class1").as_string(), a.node().attribute("class2").as_string(),
                             a.node().attribute("class3").as_string(), a.node().attribute("angle").as_double() * 180 / M_PI,
                             a.node().attribute("k").as_double());
    }
}

std::vector<ForcefieldAngleTerm> XmlAngles::toVector()
{
    std::vector<ForcefieldAngleTerm> result;
    for (auto &angle : angles_)
        result.emplace_back(std::get<0>(angle), std::get<1>(angle), std::get<2>(angle), AngleFunctions::Form::Harmonic,
                            std::format("k={} eq={}", std::get<4>(angle), std::get<3>(angle)));
    return result;
}

void XmlAngles::clear() { angles_.clear(); }

int XmlAngles::size() const { return angles_.size(); }

// XML atoms

XmlAtoms::XmlAtoms() {}

void XmlAtoms::readFile(const pugi::xml_node &root)
{
    atoms_.clear();

    for (auto &b : root.select_nodes("/ForceField/AtomTypes/Type"))
    {
        auto nonbonded = root.select_node(
            std::format("/ForceField/NonbondedForce/Atom[@type = '{}']", b.node().attribute("name").as_string()).c_str());

        atoms_.emplace_back(b.node().attribute("name").as_string(), b.node().attribute("class").as_string(),
                            b.node().attribute("element").as_string(), b.node().attribute("mass").as_double(),
                            nonbonded.node().attribute("charge").as_double(),
                            // Convert sigma from nm to �
                            nonbonded.node().attribute("sigma").as_double() * 10,
                            nonbonded.node().attribute("epsilon").as_double());
    }
}

void XmlAtoms::clear() { atoms_.clear(); }

int XmlAtoms::size() const { return atoms_.size(); }

std::vector<ForcefieldAtomType> XmlAtoms::toVector()
{
    std::vector<ForcefieldAtomType> result;
    int index = 0;
    for (auto &at : atoms_)
    {
        std::vector<double> params = {std::get<6>(at), std::get<5>(at)};
        result.emplace_back(Elements::element(std::get<2>(at)), index++, std::get<1>(at), "", "", std::get<4>(at), params);
    }
    return result;
}

// XML bonds

XmlBonds::XmlBonds() {}

void XmlBonds::readFile(const pugi::xml_node &root)
{
    bonds_.clear();

    for (auto &b : root.select_nodes("/ForceField/HarmonicBondForce/Bond"))
    {
        bonds_.emplace_back(b.node().attribute("class1").as_string(), b.node().attribute("class2").as_string(),
                            // Convert from nm to �
                            b.node().attribute("length").as_double() * 10.0,
                            // Convert from kJ/mol/nm� to kJ/mol/Ų
                            b.node().attribute("k").as_double() / 100.0);
    }
}

std::vector<ForcefieldBondTerm> XmlBonds::toVector()
{
    std::vector<ForcefieldBondTerm> result;
    for (auto &bond : bonds_)
        result.emplace_back(std::get<0>(bond), std::get<1>(bond), BondFunctions::Form::Harmonic,
                            std::format("k={} eq={}", std::get<3>(bond), std::get<2>(bond)));
    return result;
}

void XmlBonds::clear() { bonds_.clear(); }

int XmlBonds::size() const { return bonds_.size(); }

// XML impropers

XmlImpropers::XmlImpropers() {}

void XmlImpropers::readFile(const pugi::xml_node &root)
{
    impropers_.clear();

    for (auto &i : root.select_nodes("/ForceField/PeriodicTorsionForce/Improper"))
    {
        impropers_.emplace_back(i.node().attribute("class1").as_string(), i.node().attribute("class2").as_string(),
                                i.node().attribute("class3").as_string(), i.node().attribute("class4").as_string(),
                                i.node().attribute("k1").as_double(), i.node().attribute("k2").as_double(),
                                i.node().attribute("k3").as_double(), i.node().attribute("k4").as_double(),
                                i.node().attribute("periodicity1").as_int(), i.node().attribute("periodicity2").as_int(),
                                i.node().attribute("periodicity3").as_int(), i.node().attribute("periodicity4").as_int(),
                                i.node().attribute("phase1").as_double(), i.node().attribute("phase2").as_double(),
                                i.node().attribute("phase3").as_double(), i.node().attribute("phase4").as_double());
    }
}

std::vector<ForcefieldImproperTerm> XmlImpropers::toVector()
{
    std::vector<ForcefieldImproperTerm> result;
    for (auto &improper : impropers_)
    {
        std::vector<double> ks({std::get<4>(improper), std::get<5>(improper), std::get<6>(improper), std::get<7>(improper)}),
            phases({std::get<12>(improper), std::get<13>(improper), std::get<14>(improper), std::get<15>(improper)});
        std::vector<int> ns({std::get<8>(improper), std::get<9>(improper), std::get<10>(improper), std::get<11>(improper)});

        std::string paramString;
        auto index = 0;
        for (auto n : ns)
        {
            paramString += std::format("k{}={} ", n, (phases[index] > 3.14 && phases[index] < 3.15 ? -1 : 1) * ks[index]);

            ++index;
        }

        result.emplace_back(std::get<0>(improper), std::get<1>(improper), std::get<2>(improper), std::get<3>(improper),
                            TorsionFunctions::Form::CosN, paramString);
    }
    return result;
}

void XmlImpropers::clear() { impropers_.clear(); }

int XmlImpropers::size() const { return impropers_.size(); }

// XML torsions

XmlTorsions::XmlTorsions() {}

void XmlTorsions::readFile(const pugi::xml_node &root)
{
    torsions_.clear();

    for (auto &t : root.select_nodes("/ForceField/PeriodicTorsionForce/Proper"))
    {
        torsions_.emplace_back(t.node().attribute("class1").as_string(), t.node().attribute("class2").as_string(),
                               t.node().attribute("class3").as_string(), t.node().attribute("class4").as_string(),
                               t.node().attribute("k1").as_double(), t.node().attribute("k2").as_double(),
                               t.node().attribute("k3").as_double(), t.node().attribute("k4").as_double(),
                               t.node().attribute("periodicity1").as_int(), t.node().attribute("periodicity2").as_int(),
                               t.node().attribute("periodicity3").as_int(), t.node().attribute("periodicity4").as_int(),
                               t.node().attribute("phase1").as_double(), t.node().attribute("phase2").as_double(),
                               t.node().attribute("phase3").as_double(), t.node().attribute("phase4").as_double());
    }
}

std::vector<ForcefieldTorsionTerm> XmlTorsions::toVector()
{
    std::vector<ForcefieldTorsionTerm> result;
    for (auto &torsion : torsions_)
    {
        std::vector<double> ks({std::get<4>(torsion), std::get<5>(torsion), std::get<6>(torsion), std::get<7>(torsion)}),
            phases({std::get<12>(torsion), std::get<13>(torsion), std::get<14>(torsion), std::get<15>(torsion)});
        std::vector<int> ns({std::get<8>(torsion), std::get<9>(torsion), std::get<10>(torsion), std::get<11>(torsion)});

        std::string paramString;
        auto index = 0;
        for (auto n : ns)
        {
            paramString += std::format("k{}={} ", n, (phases[index] > 3.14 && phases[index] < 3.15 ? -1 : 1) * ks[index]);

            ++index;
        }

        result.emplace_back(std::get<0>(torsion), std::get<1>(torsion), std::get<2>(torsion), std::get<3>(torsion),
                            TorsionFunctions::Form::CosN, paramString);
    }
    return result;
}

void XmlTorsions::clear() { torsions_.clear(); }

int XmlTorsions::size() const { return torsions_.size(); }

// XML tree

XmlTreeIndex::XmlTreeIndex(int row, int column, pugi::xml_node node) : row_(row), column_(column), node_(node) {}

XmlTree::XmlTree() : atoms_() {}

void XmlTree::readFile(const pugi::xml_node &root)
{
    root_ = root;
    atoms_.readFile(root);
    bonds_.readFile(root);
    angles_.readFile(root);
    torsions_.readFile(root);
    impropers_.readFile(root);
}

// Atoms
const XmlAtoms &XmlTree::atoms() const { return atoms_; }

// Bonds
const XmlBonds &XmlTree::bonds() const { return bonds_; }

// Angles
const XmlAngles &XmlTree::angles() const { return angles_; }

// Torsions
const XmlTorsions &XmlTree::torsions() const { return torsions_; }

// Impropers
const XmlImpropers &XmlTree::impropers() const { return impropers_; }

std::shared_ptr<Forcefield_XML> XmlTree::toForcefield()
{
    auto ff = std::make_shared<Forcefield_XML>(name_, atoms_.toVector(), bonds_.toVector(), angles_.toVector(),
                                               torsions_.toVector(), impropers_.toVector());
    ff->prepare();
    return ff;
}

void XmlTree::setName(std::string name) { name_ = name; }

void XmlTree::resetXml()
{
    atoms_.clear();
    bonds_.clear();
    angles_.clear();
    torsions_.clear();
    impropers_.clear();
}