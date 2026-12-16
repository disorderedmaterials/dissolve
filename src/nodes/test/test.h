// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#pragma once

#include "classes/structure.h"
#include "math/data2D.h"
#include "nodes/node.h"
#include "nodes/structure/configuration.h"

// Test Node
class TestNode : public Node
{
    public:
    TestNode(Graph *parentGraph);
    ~TestNode() override = default;

    /*
     * Definition
     */
    private:
    // Current iteration
    int iteration_{0};
    // 1D sine data
    Data1D sineData1D_;
    // 1D cosine data
    Data1D cosineData1D_;
    // 2D sinusoidal data
    Data2D sinusoidalData2D_;
    // Configuration pointer input
    ConfigurationNode *configuration_{nullptr};
    // Optional configuration output
    std::optional<ConfigurationNode> optionalConfiguration_;
    // Whether our processing loop creates a valid optional Configuration data
    bool createConfiguration_{false};
    // Number
    Number number_;
    // Number vector
    std::vector<Number> numberVector_;
    // Optional number
    std::optional<Number> optionalNumber_;
    // Variant
    using TestVariant = VariantParameterData<Structure, Number, std::string, ConfigurationNode *>;
    TestVariant variant_;
    // Test string
    char char_;
    char *charPtr_;
    std::string message_;
    std::vector<char> messageParts_;

    public:
    // Return type of the node
    std::string_view type() const override;
    // Return short summary of the node's purpose
    std::string_view summary() const override;
    // Return the optional Configuration
    const std::optional<ConfigurationNode> &optionalConfiguration() const;
    // Set the variant
    template <class T> void setVariant(T value)
    {
        variant_.data = value;
        setUpdateRequired();
    }
    // Return the variant
    TestVariant variant();

    private:
    // Emplace an example sine dataset with a given phase angle (phi)
    void emplaceSine(double phi = 0);
    // Emplace an example cosine dataset with a given phase angle (phi)
    void emplaceCosine(double phi = 0);
    // Emplace an example 2D sinusoid dataset with a given phase angle (phi)
    void shiftSinusoid2D(double phi);

    /*
     * Processing
     */
    protected:
    // Perform processing
    NodeConstants::ProcessResult process() override;
};
