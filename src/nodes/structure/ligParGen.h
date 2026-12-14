// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#pragma once

#include "../tests/tempFile.h"
#include "base/applicative.h"
#include "base/enumOptions.h"
#include "nodes/structure/speciesBase.h"
#include <filesystem>
#include <memory>

class LigParGenNode : public Node
{
    using TempDir = UnitTest::TempObject;
    using ParsedStructureAtom = std::tuple<std::string, Vector3, int, std::vector<int>>;

    public:
    LigParGenNode(Graph *parentGraph);
    ~LigParGenNode() override = default;

    enum ChargeModel
    {
        CM1A,
        CM1A_LBCC
    };
    // Return enum option info for LPGChargeModels
    static EnumOptions<ChargeModel> lpgChargeModels();

    /*
     * Definition
     */
    public:
    // Return type of the node
    std::string_view type() const override;
    // Return short summary of the node's purpose
    std::string_view summary() const override;

    /*
     * Data
     */
    private:
    // Number of atoms parsed from LigParGen's output XYZ file
    std::optional<int> nAtomsParsed_{0};
    // SMILES string
    std::string smiles_;
    // Input structure
    Structure structure_;
    // Molecule name
    std::string molName_;
    // Residue name
    std::string residueName_;
    // Charge model to be used by LigParGen
    LigParGenNode::ChargeModel chargeModel_{CM1A_LBCC};
    // Path to LibParGen executable
    std::string ligParGenPath_ = "ligpargen";

    private:
    // Set of existing lpg output directory names
    inline static std::set<std::string> lpgOutputDirs_;
    // Output directory for this node
    std::optional<TempDir> dir_;

    private:
    // Initialise the node's output directory references
    void initialiseOutputDirectory();
    // Parse a LigParGen output XYZ structure block
    Parsers::Parser<std::tuple<int, std::vector<ParsedStructureAtom>>> structureBlock();
    // Parse a LigParGen output XYZ structure atom
    Parsers::Parser<ParsedStructureAtom> structureAtom();
    // Read structure from the specified file parser
    NodeConstants::ProcessResult read(std::istream &input);

    public:
    // Return the path to this node's LigParGen output data
    const std::optional<TempDir> &dir() const;
    // Return the node's contained structure
    const Structure &structure() const;

    /*
     * Processing
     */
    protected:
    // Perform processing
    NodeConstants::ProcessResult process() override;
};

EnumOptions<LigParGenNode::ChargeModel> getEnumOptions(LigParGenNode::ChargeModel);
