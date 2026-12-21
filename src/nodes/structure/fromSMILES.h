// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#pragma once

#include "base/applicative.h"
#include "base/enumOptions.h"
#include "math/vector3.h"
#include "nodes/node.h"
#include "nodes/structure/ligParGenClasses.h"
#include "utils/temp.h"
#include <filesystem>
#include <memory>

class FromSMILESNode : public Node
{
    public:
    FromSMILESNode(Graph *parentGraph);
    ~FromSMILESNode() override = default;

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
    // SMILES string
    std::string smiles_;
    // Structure
    Structure structure_;
    // Forcefield
    std::shared_ptr<Forcefield> ff_{std::make_shared<Forcefield>()};
    // Charge model to be used by LigParGen
    LigParGenParser::ChargeModel chargeModel_{LigParGenParser::CM1A_LBCC};
    // LigParGen parser object
    LigParGenParser parser_;
    // Path to LibParGen executable
    std::string ligParGenPath_;

    public:
    // Return the node's contained structure
    const Structure &structure() const;
    // Return the node's contained forcefield
    const std::shared_ptr<Forcefield> &forcefield() const;

    /*
     * Processing
     */
    protected:
    // Perform processing
    NodeConstants::ProcessResult process() override;
};
