// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "nodes/structure/configuration.h"
#include "base/serialiser.h"
#include "base/serialiserLibrary.h"
#include <algorithm>

ConfigurationNode::ConfigurationNode(Graph *parentGraph) : Node(parentGraph)
{
    // Outputs
    addPointerOutput<Configuration>("Configuration", "Configuration object", configuration_);
}

/*
 * Definition
 */

// Return type of the node
std::string_view ConfigurationNode::type() const { return "Configuration"; }

// Return short summary of the node's purpose
std::string_view ConfigurationNode::summary() const { return "A Configuration."; }

/*
 * Data
 */

// Return configuration object
Configuration &ConfigurationNode::configuration() { return configuration_; }

/*
 * Processing
 */

// Perform processing
NodeConstants::ProcessResult ConfigurationNode::process() { return NodeConstants::ProcessResult::Unchanged; }

// Save node in restart file
std::optional<SerialisedValue> ConfigurationNode::innerSaveRestart() const
{
    SerialisedValue result;
    result["temperature"] = configuration_.temperature();
    // TODO DISSOLVE2 Addressed in state data PR
    // Serialisable::ser(configuration_.atoms(), "atoms", result,
    //                      [](const ConfigurationAtom &atom)
    //                      {
    //                          SerialisedValue result;
    //                          atom.r().serialise("r", result);
    //                          return result["r"];
    //                      });

    return {result};
}

// Load node from restart file
bool ConfigurationNode::innerLoadRestart(SerialisedValue &data)
{
    // if (data.contains("temperature"))
    //     configuration_.setTemperature(data["temperature"].as_floating());
    // else
    //     return false;
    // if (data.contains("atoms"))
    // {
    //     auto pos = Deserialisable::vector<Vector3>(data["atoms"]);
    //     auto &atoms = configuration_.atoms();
    //     for (auto i = 0; i < atoms.size(); ++i)
    //         atoms[i].setR(pos[i]);
    // }
    // else
    //     return false;
    return true;
}
