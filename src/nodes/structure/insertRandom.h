// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#pragma once

#include "base/enumerated.h"
#include "base/units.h"
#include "math/vector3.h"
#include "nodes/node.h"

// Forward Declarations
class ConfigurationNode;

class InsertRandomNode : public Node
{
    public:
    InsertRandomNode(Graph *parentGraph);
    ~InsertRandomNode() override = default;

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
    public:
    // Box Scaling Type
    enum class BoxScalingType
    {
        None,
        AddVolume,
        FixedDensity
    };

    private:
    // Source Species
    const SpeciesBaseNode *species_;
    // Target configuration to insert into
    ConfigurationNode *configuration_{nullptr};
    // Box scaling type
    Enumerated<BoxScalingType> boxScaling_;
    // Target density when adding molecules (if adjusting box size)
    Number density_{1.0};
    // Units for the specified density value
    Units::DensityUnits densityUnits_{Units::GramsPerCentimetreCubedUnits};
    // Population of molecules to add
    Number population_{100};
    // The default scaling settings
    static constexpr bool defaultScale_{true};
    // Flags controlling box axis scaling
    bool scaleA_{defaultScale_}, scaleB_{defaultScale_}, scaleC_{defaultScale_};
    // Whether to rotate molecules on insertion
    bool rotate_{true};

    /*
     * Processing
     */
    protected:
    // Perform processing
    NodeConstants::ProcessResult process() override;
};

EnumOptions<InsertRandomNode::BoxScalingType> getEnumOptions(InsertRandomNode::BoxScalingType);

inline EnumeratedData<InsertRandomNode::BoxScalingType> getEnumeratedOptions(InsertRandomNode::BoxScalingType)
{
    return EnumeratedData<InsertRandomNode::BoxScalingType>(
        {{InsertRandomNode::BoxScalingType::None, "None", "Box geometry / volume will remain unchanged"},
         {InsertRandomNode::BoxScalingType::AddVolume, "AddVolume",
          "Scale Box volume to accommodate new species at the supplied density"},
         {InsertRandomNode::BoxScalingType::FixedDensity, "FixedDensity",
          "Scale current Box volume to give, after addition of the current species, the supplied overall density"}},
        InsertRandomNode::BoxScalingType::AddVolume);
}