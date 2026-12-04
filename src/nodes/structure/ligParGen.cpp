// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "nodes/structure/ligParGen.h"
#include "../tests/tempFile.h"
#include <cstdlib>
#include <sstream>
#include <string>

LigParGenNode::LigParGenNode(Graph *parentGraph)
{
    // Inputs
    addInput<std::string>("SMILES", "SMILES string describing the chemical structure for forcefield generation", smiles_);
    addInput<Structure>("Structure", "Input structure for forcefield generation", structure_);

    // Outputs
    addPointerOutput<const SpeciesBaseNode *>("Species", "Species created from the LigParGen output coordinates", species_);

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

// Return the path to this node's LigParGen output data
const LigParGenNode::TempDir *LigParGenNode::dir() const { return thisLPGDir_.get(); }

/*
 * Processing
 */

// Perform processing
NodeConstants::ProcessResult LigParGenNode::process()
{
    initialise();

    // Check LigParGen can actually be called
    if (std::system("ligpargen --version") != 0)
        return error("Attempted to call executable 'ligpargen', but none was found.");
    else
        message("Found ligpargen executable, output will be temporarily stored at {}", thisLPGDir_->operator std::string());

    auto lpgCmd = "ligpargen -s " + smiles_ + " -n " + molName_ + " -r " +
                  std::string(residueName_.empty() ? molName_ : residueName_) + " -c 0 -cgen " +
                  lpgChargeModels().keywordFromInt(chargeModel_) + " -p " + thisLPGDir_->operator std::string();

    auto res = std::system(lpgCmd.c_str());
    message("Executing system command:\n {}", lpgCmd);
    if (res != 0)
        return error("System command failed.");

    return NodeConstants::ProcessResult::Success;
}
