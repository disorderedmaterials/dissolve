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
    addOption("LigParGenPath", "Path to the directory containing the LigParGen executable", ligParGenPath_);
    addOption("MoleculeName", "Name of the molecule", molName_);
    addOption("ResidueName", "Name of the chemical species residue", residueName_);
    addOption("ChargeModel", "1.14 * CM1A-LBCC for neutral molecules (default), otherwise 1.14 * CM1A for charged molecules",
              chargeModel_);
}

// Return enum option info for PartialsMethod
EnumOptions<LigParGenNode::ChargeModel> LigParGenNode::chargeModel()
{
    return EnumOptions<LigParGenNode::ChargeModel>("ChargeModel",
                                                   {{LigParGenNode::CM1A, "CM1A"}, {LigParGenNode::CM1A_LBCC, "CM1A-LBCC"}});
}
EnumOptions<LigParGenNode::ChargeModel> getEnumOptions(LigParGenNode::ChargeModel) { return LigParGenNode::chargeModel(); }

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

// Initialise the node's output directory references
void LigParGenNode::initialiseOutputDirectory()
{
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
    auto [dirName, _] = lpgOutputDirs_.insert(std::string("dissolve_lpg_" + molName_ + "_" + std::format("{}", idMatchCount)));

    if (!dir_)
        dir_.emplace(static_cast<std::filesystem::path>(TempDir{}), *dirName);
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

    structure_.clear();
    for (auto &[elem, v, atomType, bondIndices] : atoms)
        structure_.addAtom(Elements::element(elem), v);
    assert(nAtoms == atoms.size());

    return NodeConstants::ProcessResult::Success;
}

// Return the path to this node's LigParGen output data
const std::optional<LigParGenNode::TempDir> &LigParGenNode::dir() const { return dir_; }

// Return the node's contained structure
const Structure &LigParGenNode::structure() const { return structure_; }

/*
 * Processing
 */

// Perform processing
NodeConstants::ProcessResult LigParGenNode::process()
{
    initialiseOutputDirectory();

    // Check LigParGen can actually be called
    auto ligParGenExe = std::string("ligpargen");
    if (!ligParGenPath_.empty() && std::filesystem::exists(std::filesystem::path(ligParGenPath_)))
        ligParGenExe = (std::filesystem::path(ligParGenPath_) / std::filesystem::path(ligParGenExe)).string();

    if (std::system((ligParGenExe + std::string(" --version")).data()) != 0)
        return error("Attempted to call executable '{}', but none was found.\n", ligParGenExe);
    else if (!dir_)
        return error("No temporary directory for LigPargGen output was found.\n");
    else
        message("Found ligpargen executable, output will be temporarily stored at {}\n", dir_->operator std::string());

    // Prepare the ligpargen command
    auto lpgCmd = std::format("{} -s \"{}\" -n \"{}\" -r \"{}\" -c 0 -cgen \"{}\" -p {}", ligParGenExe, smiles_, molName_,

                              std::string(residueName_.empty() ? molName_ : residueName_),

                              chargeModel().keywordFromInt(chargeModel_), dir_->operator std::string());

    // Call LigParGen
    auto res = std::system(lpgCmd.c_str());
    message("Executing system command:\n {}\n", lpgCmd);
    if (res != 0)
        return error("System command failed.");

    // Find the output xyz file for the molecule and create a structure from it
    auto xyzName = molName_ + ".tinker.xyz";
    if (!dir_->childExists(xyzName))
        error("LigParGen output file '{}' does not exist", xyzName);

    const auto xyzFilePath = (dir_->operator std::filesystem::path() / xyzName).string();

    message("Reading XYZ structure from '{}'...\n", xyzFilePath);

    structure_.clear();

    std::ifstream infile{xyzFilePath};
    if (!infile)
        return error("Couldn't open file '{}' for loading XYZ data.\n", xyzFilePath);

    auto status = read(infile);

    if (infile.is_open())
        infile.close();

    dir_.reset();

    return status;
}
