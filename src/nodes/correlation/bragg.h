// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#pragma once

#include "classes/braggReflection.h"
#include "classes/kVector.h"
#include "math/function1D.h"
#include "math/history.h"
#include "nodes/node.h"
#include "nodes/structure/configuration.h"

// Forward Declarations
class PartialSet;

class BraggNode : public Node
{
    public:
    BraggNode(Graph *parentGraph);
    ~BraggNode() override = default;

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
    // Target configuration
    ConfigurationNode *configuration_{nullptr};
    // Number of historical data sets to combine into final reflection data
    std::optional<Number> averagingLength_{5};
    // Bragg intensity scaling factor accounting for number of repeat units in Configuration
    Vector3i multiplicity_{1, 1, 1};
    // Resolution (bin width) in Q space to use when calculating Bragg reflections
    Number qDelta_{0.001};
    // Maximum Q value for Bragg calculation
    Number qMax_{1.0};
    // Minimum Q value for Bragg calculation
    Number qMin_{0.01};
    // Unweighted S(Q)
    PartialSet *unweightedSQ_{nullptr};
    // Broadening function to apply to Bragg S(Q)
    Function1DWrapper braggQBroadening_{Functions1D::Form::GaussianC2, {0.0, 0.02}};
    // Bragg reflections
    std::optional<BraggReflectionVector> braggReflections_;
    // Bragg reflections history
    History<BraggReflectionVector> braggReflectionHistory_;
    // Bragg partials
    std::optional<Array2D<Data1D>> braggPartials_;

    public:
    // Get reflections data
    const std::vector<BraggReflection> &braggReflections();

    /*
     * Processing
     */
    private:
    // Calculate Bragg terms
    bool calculateBraggTerms();
    // Form partial and total reflection functions from calculated reflection data
    bool formReflectionFunctions();
    // Re-bin reflection data into supplied arrays
    bool reBinReflections();

    protected:
    // Perform processing
    NodeConstants::ProcessResult process() override;
};
