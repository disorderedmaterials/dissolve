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
    // Set up the test graph
    TestGraph testGraph;
    testGraph.createNode("LigParGen", "lpg");
    auto lpgNode = static_cast<LigParGenNode *>(testGraph.findNode("lpg"));
    lpgNode->setInput("SMILES", std::string("Cn1cnc2n(C)c(=O)n(C)c(=O)c12"));
    lpgNode->setOption("MoleculeName", std::string("CAF"));
    ASSERT_FALSE(lpgNode->run() == NodeConstants::ProcessResult::Failed);
    ASSERT_TRUE(lpgNode->dir()->exists());
    testGraph.removeNode(static_cast<Node *>(lpgNode));
    ASSERT_FALSE(lpgNode->dir()->exists());
}
} // namespace UnitTest
