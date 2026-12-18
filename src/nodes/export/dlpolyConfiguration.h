// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#pragma once

#include "nodes/node.h"
#include <iostream>
#include <sstream>

// Forward Declarations
class ConfigurationNode;

class ExportDLPOLYConfigurationNode : public Node
{
    public:
    ExportDLPOLYConfigurationNode(Graph *parentGraph);
    ~ExportDLPOLYConfigurationNode() override = default;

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
    // File path
    std::filesystem::path filePath_;
    // Whether to tag (suffix) the filename with the current iteration index
    bool tagWithIteration_{false};
    // Target configuration
    ConfigurationNode *configuration_{nullptr};
    // Iteration count
    int iteration_{1};

    /*
     * Processing
     */
    protected:
    // Perform processing
    NodeConstants::ProcessResult process() override;

    public:
    // Export the specified configuration
    static void exportConfiguration(const ConfigurationNode *cfg, std::string filePath);
};
