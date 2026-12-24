// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "nodes/structure/forcefieldFromSMILES.h"

ForcefieldFromSMILESNode::ForcefieldFromSMILESNode(Graph *parentGraph)
{
    // Inputs
    addInput("SMILES", "SMILES string describing the molecule", smiles_);

    // Outputs
    addOutput("Structure", "Output structure", structure_);
    addOutput("Forcefield", "Output forcefield", ff_);

    // Options
    addOption("LigParGenPath", "Path to the directory containing the LigParGen executable", ligParGenPath_);
    addOption("ChargeModel", "1.14 * CM1A-LBCC for neutral molecules (default), otherwise 1.14 * CM1A for charged molecules",
              chargeModel_);
}

/*
 * Definition
 */

// Return type of the node
std::string_view ForcefieldFromSMILESNode::type() const { return "ForcefieldFromSMILES"; }

// Return short summary of the node's purpose
std::string_view ForcefieldFromSMILESNode::summary() const
{
    return "Generate 3D structure and forcefield from a SMILES string using LigParGen";
}

// Return the node's contained structure
const Structure &ForcefieldFromSMILESNode::structure() const { return structure_; }

// Return the node's contained forcefield
const Forcefield &ForcefieldFromSMILESNode::forcefield() const { return ff_; }

/*
 * Processing
 */

// Perform processing
NodeConstants::ProcessResult ForcefieldFromSMILESNode::process()
{
    LigParGenParser parser;
    if (!parser.initialise(ligParGenPath_))
        return NodeConstants::ProcessResult::Failed;

    auto result = parser.parse(std::format("{} -s \"{}\" -n MOL -c 0 -cgen \"{}\" -p {}", parser.exe().string(), smiles_,
                                           LigParGenParser::chargeModel().keywordFromInt(chargeModel_),
                                           static_cast<std::string>(*parser.dir())))
                      ? NodeConstants::ProcessResult::Success
                      : NodeConstants::ProcessResult::Failed;

    structure_ = parser.structure();
    ff_ = parser.ff();
    return result;
}