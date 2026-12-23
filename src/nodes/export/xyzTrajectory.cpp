// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "nodes/export/xyzTrajectory.h"
#include "classes/atomType.h"
#include "nodes/structure/configuration.h"
#include <fstream>

ExportXYZTrajectoryNode::ExportXYZTrajectoryNode(Graph *parentGraph) : Node(parentGraph)
{
    // Inputs
    addInput("Configuration", "Configuration from which Trajectory will be exported", configuration_);

    // Options
    addOption("FilePath", "File path", filePath_);
    addOption("Extended", "Extended XYZ format", extended_);
}

/*
 * Definition
 */

// Return type of the node
std::string_view ExportXYZTrajectoryNode::type() const { return "ExportXYZTrajectory"; }

// Return short summary of the node's purpose
std::string_view ExportXYZTrajectoryNode::summary() const
{
    return "Export configuration coordinates as sequential frames of a trajectory.";
}

/*
 * Processing
 */

// Perform processing
NodeConstants::ProcessResult ExportXYZTrajectoryNode::process()
{
    auto filePath = filePath_.string();

    message("Exporting XYZ trajectory file to '{}'...\n", filePath);

    std::ofstream outfile(filePath);
    std::ostream_iterator<char> out(outfile);

    std::format_to(out, "{}\n", configuration_->nAtoms());
    std::format_to(out, "{} @ {}\n", configuration_->name(), configuration_->version());

    for (const auto &i : configuration_->atoms())
    {
        if (extended_)
            std::format_to(out, "{:<3}   {:15.9f}  {:15.9f}  {:15.9f}  {:<6d}  {}\n", Elements::symbol(i.speciesAtom()->Z()),
                           i.r().x, i.r().y, i.r().z, i.speciesAtom()->index() + 1, i.speciesAtom()->atomType()->name());
        else
            std::format_to(out, "{:<3}   {:15.9f}  {:15.9f}  {:15.9f}\n", Elements::symbol(i.speciesAtom()->Z()), i.r().x,
                           i.r().y, i.r().z);
    }
    outfile.close();

    return NodeConstants::ProcessResult::Success;
}
