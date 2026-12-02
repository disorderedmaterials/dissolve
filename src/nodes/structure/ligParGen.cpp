// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "nodes/structure/ligParGen.h"
#include "../tests/tempFile.h"
#include <cstdlib>
#include <sstream>
#include <string>

LigParGenNode::LigParGenNode(Graph *parentGraph)
{
    static auto lpgRootFound = findLPGRoot(userLPGRoot_);
    if (!lpgRootFound)
        warn("Could not find the LigParGen output directory in location {}", userLPGRoot_->operator std::string());

    userLPGRoot_ = lpgRoot_.lock();

    // Generate name, from parent Graph*, for node-local output directory
    auto *graph = static_cast<void *>(parentGraph_);
    std::stringstream ssG;
    ssG << graph;
    thisLPGDir_ = std::make_unique<TempDir>(userLPGRoot_->operator std::filesystem::path(), ssG.str() + "-" + molName_);

    // Inputs
    addInput<std::string>("SMILES", "SMILES string", smiles_);
    addInput<Structure>("Structure", "Input structure", structure_);

    // Outputs
    addPointerOutput<const SpeciesBaseNode *>("Species", "Species created from the LigParGen output coordinates", species_);

    // Options
    addOption("MoleculeName", "Name of the molecule", molName_);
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

//
bool LigParGenNode::findLPGRoot(std::shared_ptr<LigParGenNode::TempDir> &root)
{
    lpgRoot_ = root;
    return root != nullptr;
}

/*
 * Processing
 */

// Perform processing
NodeConstants::ProcessResult LigParGenNode::process()
{
    // Check LigParGen can actually be called
    if (std::system("ligpargen --version") != 0)
        return error("Attempted to call executable 'ligpargen', but none was found.");
    else
        message("Found ligpargen executable, output will be temporarily stored at {}", thisLPGDir_->operator std::string());

    /*
     * DEBUG
     */
    std::string smilesStr = "Cn1cnc2n(C)c(=O)n(C)c(=O)c12"; // Caffeine
    auto lpgCmd = "ligpargen -s " + smilesStr + " -n " + molName_ + " -r " + molName_ + " -c 0 -cgen " +
                  lpgChargeModels().keywordFromInt(chargeModel_) + " -p " + thisLPGDir_->operator std::string();

    std::system(lpgCmd.c_str());
    // message("Command: {}", lpgCmd);
    /*
     * DEBUG
     */

    return NodeConstants::ProcessResult::Success;
}
