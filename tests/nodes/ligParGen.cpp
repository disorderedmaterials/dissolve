// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "nodes/structure/ligParGen.h"
#include "nodes/dissolve.h"
#include "nodes/registry.h"
#include "tests/testGraph.h"
#include <gtest/gtest.h>

namespace UnitTest
{
TEST(LigParGenNodeTest, BasicOutput)
{
    // Set up the test graph, using the molecule caffeine as an example
    TestGraph testGraph;
    testGraph.createNode("LigParGen", "lpg");
    auto lpgNode = static_cast<LigParGenNode *>(testGraph.findNode("lpg"));
    lpgNode->setInput("SMILES", std::string("Cn1cnc2n(C)c(=O)n(C)c(=O)c12"));
    lpgNode->setOption("MoleculeName", std::string("CAF"));
    ASSERT_FALSE(lpgNode->run() == NodeConstants::ProcessResult::Failed);
    const auto parsedStructure = lpgNode->structure();
    const auto nAtomsParsed = lpgNode->nAtomsParsed();

    // Check the node has stored the LigParGen output data
    const auto outputPath = lpgNode->dir()->operator std::filesystem::path();
    ASSERT_TRUE(lpgNode->dir()->exists());
    const auto xyzName = lpgNode->findOption("MoleculeName")->get<std::string>() + ".tinker.xyz";
    ASSERT_TRUE(lpgNode->dir()->childExists(xyzName));
    testGraph.removeNode(static_cast<Node *>(lpgNode));

    // Check the LigParGen output data has been cleaned up for this node, once removed
    auto removed = std::filesystem::exists(outputPath);
    ASSERT_FALSE(removed);

    // Check that a structure has been created with the expected number of atoms
    ASSERT_TRUE(nAtomsParsed.has_value() && *nAtomsParsed == parsedStructure.nAtoms());
}
} // namespace UnitTest
