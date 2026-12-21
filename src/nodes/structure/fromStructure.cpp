// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "nodes/structure/fromStructure.h"

FromStructureNode::FromStructureNode(Graph *parentGraph)
{
    // Inputs
    addInput("Structure", "Structure for forcefield generation", inputStructure_);

    // Outputs
    addOutput("Structure", "Output structure", outputStructure_);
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
std::string_view FromStructureNode::type() const { return "FromStructure"; }

// Return short summary of the node's purpose
std::string_view FromStructureNode::summary() const
{
    return "Create a structure from LigParGen from a SMILES string to describing the chemical species";
}

// Return the node's contained structure
const Structure &FromStructureNode::structure() const { return outputStructure_; }

// Return the node's contained forcefield
const Forcefield &FromStructureNode::forcefield() const { return ff_; }

/*
 * Processing
 */

// Perform processing
NodeConstants::ProcessResult FromStructureNode::process()
{
    LigParGenParser parser;

    if (!parser.initialise(ligParGenPath_))
        return NodeConstants::ProcessResult::Failed;

    auto resourcePath = parser.dir()->operator std::string();
    auto pdbPath = resourcePath + "/fromStructure.pdb";

    message("Exporting PDB file to '{}'...\n", pdbPath);

    std::ofstream outfile(pdbPath);
    std::ostream_iterator<char> out(outfile);

    int atomCount = 1;
    for (const auto &i : inputStructure_.atoms())
        std::format_to(out, "ATOM  {:<5d} {:<4s}  UNK A   1    {:8.3f}{:8.3f}{:8.3f}  1.00  0.00           {:>2s}\n",
                       ++atomCount, Elements::symbol(i->Z()), i->r().x, i->r().y, i->r().z, Elements::symbol(i->Z()));
    outfile.close();

    auto result = parser.parse(std::format("{} -i \"{}\" -n MOL -c 0 -cgen \"{}\" -p {}", parser.exe().string(), pdbPath,
                                           LigParGenParser::chargeModel().keywordFromInt(chargeModel_), resourcePath))
                      ? NodeConstants::ProcessResult::Success
                      : NodeConstants::ProcessResult::Failed;

    outputStructure_ = parser.structure();
    ff_ = parser.ff();
    return result;
}