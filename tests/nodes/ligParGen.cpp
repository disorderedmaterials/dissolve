// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "nodes/structure/ligParGen.h"
#include "nodes/dissolve.h"
#include "nodes/registry.h"
#include "tests/testGraph.h"
#include <gtest/gtest.h>

namespace UnitTest
{
TEST(LigParGenNodeTest, Setup)
{
    // Set up the test graph
    TestGraph testGraph;
    testGraph.createNode("LigParGen", "lpg");
    ASSERT_FALSE(testGraph.findNode("lpg")->run() == NodeConstants::ProcessResult::Failed);
}
} // namespace UnitTest
