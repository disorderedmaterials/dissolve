// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#pragma once

#include "nodes/node.h"
#include "nodes/structure/configuration.h"

class ReplicatedConfigurationNode : public Node
{
    public:
    ReplicatedConfigurationNode(Graph *parentGraph);
    ~ReplicatedConfigurationNode() override = default;

    /*
     * Definition
     */
    public:
    std::string_view type() const override;
    std::string_view summary() const override;

    /*
     * Data
     */
    private:
    // Input configuration
    ConfigurationNode *configuration_{nullptr};
    // Repeat amounts
    Vector3i repeat_;
    // Molecule grouping
    bool grouping_{false};
    // Supercell configuration
    ConfigurationNode replicated_;

    /*
     * Processing
     */
    protected:
    // Perform processing
    NodeConstants::ProcessResult process() override;
};
