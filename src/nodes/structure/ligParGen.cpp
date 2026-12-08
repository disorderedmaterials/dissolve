// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "nodes/structure/ligParGen.h"
#include "../tests/tempFile.h"
#include "base/parserLibrary.h"
#include "nodes/import/xyzStructure.h"
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

LigParGenNode::LigParGenNode(Graph *parentGraph)
{
    // Inputs
    addInput("SMILES", "SMILES string describing the chemical structure for forcefield generation", smiles_);
    addInput("Structure", "Input structure for forcefield generation", structure_);

    // Outputs
    addOutput("Structure", "Output structure", structure_);

    // Options
    addOption("MoleculeName", "Name of the molecule", molName_);
    addOption("ResidueName", "Name of the chemical species residue", residueName_);
    addOption("ChargeModel", "1.14 * CM1A-LBCC for neutral molecules (default), otherwise 1.14 * CM1A for charged molecules",
              chargeModel_);
}

// Return enum option info for PartialsMethod
EnumOptions<LigParGenNode::LPGChargeModel> LigParGenNode::lpgChargeModels()
{
    return EnumOptions<LigParGenNode::LPGChargeModel>("PartialsMethod",
                                                      {{LigParGenNode::CM1A, "CM1A"}, {LigParGenNode::CM1A_LBCC, "CM1A-LBCC"}});
}
EnumOptions<LigParGenNode::LPGChargeModel> getEnumOptions(LigParGenNode::LPGChargeModel)
{
    return LigParGenNode::lpgChargeModels();
}

/*
 * Definition
 */

// Return type of the node
std::string_view LigParGenNode::type() const { return "LigParGen"; }

// Return short summary of the node's purpose
std::string_view LigParGenNode::summary() const
{
    return "Create a species from LigParGen, using a structure or SMILES string";
}

// Find the temporary directory in which all LigParGen output will be stored
bool LigParGenNode::findLPGRoot(std::shared_ptr<LigParGenNode::TempDir> &root)
{
    globalLPGRoot_ = root;
    return root != nullptr;
}

// Initialise the node's output directory references
void LigParGenNode::initialise()
{
    static auto lpgRootFound = findLPGRoot(lpgRoot_);
    if (!lpgRootFound)
        warn("Could not find the LigParGen output directory in location {}", lpgRoot_->operator std::string());

    lpgRoot_ = globalLPGRoot_.lock();

    // Generate name for output tempdir
    if (molName_.empty())
        molName_ = "MOL";
    int idMatchCount = 0;
    for (const auto &id : lpgOutputDirs_)
    {
        std::size_t charLoc = id.rfind('_');
        auto item = id.substr(charLoc, 0);
        if (item == molName_)
            ++idMatchCount;
    }
    auto [dirName, _] = lpgOutputDirs_.insert(std::string(molName_ + "_" + std::format("{}", idMatchCount)));

    if (thisLPGDir_ == nullptr)
        thisLPGDir_ = std::make_unique<TempDir>(lpgRoot_->operator std::filesystem::path(), *dirName);
}

// Parse a LigParGen output XYZ structure atom
Parsers::Parser<LigParGenNode::ParsedStructureAtom> LigParGenNode::structureAtom()
{
    using namespace Parsers;
    auto parser = maybe(spaces()) >> integer() >> spaces() >> alphanums() & spaces() >> vector3() & spaces() >> integer() &
                  spaces() >> some(integer() << maybe(inlineSpaces())) << toEndOfLine();
    return parser;
}

// Parse a LigParGen output XYZ structure block
Parsers::Parser<std::tuple<int, std::vector<LigParGenNode::ParsedStructureAtom>>> LigParGenNode::structureBlock()
{
    using namespace Parsers;
    auto parser =
        maybe(inlineSpaces()) >> natural() << newlines() & some(structureAtom() << maybe(inlineSpaces()) << maybe(newlines()));
    // maybe(inlines() >> newlines()) >> some(structureAtom() << maybe(inlineSpaces()) << maybe(newlines()));
    return parser;
}

// Read structure from the specified input stream
NodeConstants::ProcessResult LigParGenNode::read(std::istream &input)
{
    using namespace Parsers;
    auto xyz = structureBlock().parse(input);

    if (!xyz)
        return NodeConstants::ProcessResult::Failed;
    auto &rest = std::get<1>(*xyz);
    auto &[nAtoms, atoms] = std::get<0>(*xyz);
    nAtomsParsed_.emplace(nAtoms);

    structure_.clear();
    for (auto &[elem, v, atomType, bondIndices] : atoms)
        structure_.addAtom(Elements::element(elem), v);
    assert(nAtoms == atoms.size());

    return NodeConstants::ProcessResult::Success;
}

// Return the path to this node's LigParGen output data
const LigParGenNode::TempDir *LigParGenNode::dir() const { return thisLPGDir_.get(); }

// Return the node's contained structure
const Structure &LigParGenNode::structure() const { return structure_; }

// Return the number of atoms parsed from LigParGen's output XYZ file
std::optional<int> LigParGenNode::nAtomsParsed() const { return nAtomsParsed_; }

/*
 * Processing
 */

// Perform processing
NodeConstants::ProcessResult LigParGenNode::process()
{
    initialise();

    // Check LigParGen can actually be called
    if (std::system("ligpargen --version") != 0)
        return error("Attempted to call executable 'ligpargen', but none was found.\n");
    else
        message("Found ligpargen executable, output will be temporarily stored at {}\n", thisLPGDir_->operator std::string());

    auto lpgCmd = "ligpargen -s " + smiles_ + " -n " + molName_ + " -r " +
                  std::string(residueName_.empty() ? molName_ : residueName_) + " -c 0 -cgen " +
                  lpgChargeModels().keywordFromInt(chargeModel_) + " -p " + thisLPGDir_->operator std::string();

    // Call LigParGen
    auto res = std::system(lpgCmd.c_str());
    message("Executing system command:\n {}\n", lpgCmd);
    if (res != 0)
        return error("System command failed.");

    // Find the output xyz file for the molecule and create a structure from it
    auto xyzName = molName_ + ".tinker.xyz";
    if (!thisLPGDir_->childExists(xyzName))
        error("LigParGen output file '{}' does not exist", xyzName);

    const auto xyzFilePath = (thisLPGDir_->operator std::filesystem::path() / xyzName).string();

    message("Reading XYZ structure from '{}'...\n", xyzFilePath);

    structure_.clear();

    std::ifstream infile{xyzFilePath};
    if (!infile)
        return error("Couldn't open file '{}' for loading XYZ data.\n", xyzFilePath);

    return read(infile);
}
