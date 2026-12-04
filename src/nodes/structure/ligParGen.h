// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#pragma once

#include "../tests/tempFile.h"
#include "base/enumOptions.h"
#include "nodes/structure/speciesBase.h"
#include <filesystem>
#include <memory>

class LigParGenNode : public Node
{
    using TempDir = UnitTest::TempObject;

    public:
    LigParGenNode(Graph *parentGraph);
    ~LigParGenNode() override = default;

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
    // SMILES
    std::string smiles_;
    // Input structure
    Structure structure_;
    // Output species
    const SpeciesBaseNode *species_{nullptr};
    //
    std::filesystem::path nodePath_;
    //
    std::string molName_;
    //
    std::string residueName_;
    //
    LigParGenNode::LPGChargeModel chargeModel_{CM1A_LBCC};

    protected:
    // Filesystem path to lpg temporary directory root
    inline static std::weak_ptr<TempDir> globalLPGRoot_;

    private:
    //
    inline static std::set<std::string> identifiers_;
    //
    inline static std::shared_ptr<TempDir> lpgRoot_{std::make_shared<TempDir>("lpg")};
    //
    std::unique_ptr<TempDir> thisLPGDir_{nullptr};

    private:
    //
    static bool findLPGRoot(std::shared_ptr<TempDir> &root);
    //
    void initialise();

    public:
    //
    const TempDir *dir() const;

    /*
     * Processing
     */
    protected:
    // Perform processing
    NodeConstants::ProcessResult process() override;
};

EnumOptions<LigParGenNode::LPGChargeModel> getEnumOptions(LigParGenNode::LPGChargeModel);