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
    ~LigParGenNode() override { lpgOutputDirs_.erase(thisLPGDir_->operator std::filesystem::path().filename().string()); }

    enum LPGChargeModel
    {
        CM1A,
        CM1A_LBCC
    };
    // Return enum option info for LPGChargeModels
    static EnumOptions<LPGChargeModel> lpgChargeModels();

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
    LigParGenNode::LPGChargeModel chargeModel_{CM1A_LBCC};

    protected:
    // Filesystem path to lpg temporary directory root
    inline static std::weak_ptr<TempDir> globalLPGRoot_;

    private:
    // Set of existing lpg output directory names
    inline static std::set<std::string> lpgOutputDirs_;
    // Local shared ptr to the lpg output root directory
    inline static std::shared_ptr<TempDir> lpgRoot_{std::make_shared<TempDir>("lpg")};
    // Output directory for this node
    std::unique_ptr<TempDir> thisLPGDir_{nullptr};

    private:
    // Find the temporary directory in which all LigParGen output will be stored
    static bool findLPGRoot(std::shared_ptr<TempDir> &root);
    // Initialise the node's output directory references
    void initialise();
    // Parse a LigParGen output XYZ structure block
    Parsers::Parser<std::tuple<int, std::vector<ParsedStructureAtom>>> structureBlock();
    // Parse a LigParGen output XYZ structure atom
    Parsers::Parser<ParsedStructureAtom> structureAtom();
    // Read structure from the specified file parser
    NodeConstants::ProcessResult read(std::istream &input);

    public:
    // Return the path to this node's LigParGen output data
    const TempDir *dir() const;
    // Return the node's contained structure
    const Structure &structure() const;
    // Return the number of atoms parsed from LigParGen's output XYZ file
    std::optional<int> nAtomsParsed() const;

    /*
     * Processing
     */
    protected:
    // Perform processing
    NodeConstants::ProcessResult process() override;
};

EnumOptions<LigParGenNode::LPGChargeModel> getEnumOptions(LigParGenNode::LPGChargeModel);