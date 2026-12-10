// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "base/serialiser.h"
#include "nodes/dissolve.h"
#include "nodes/math/add.h"
#include "nodes/registry.h"
#include "tests/testGraph.h"

namespace UnitTest
{
class GraphCoreTest : public ::testing::Test
{
    public:
    GraphCoreTest() {}

    // Create a graph for testing
    void createGraph()
    {
        /*
         *    Add (x)
         *    ------------------
         *   o-A = 1     result-o ---+
         *   o-B = 2           |      \        Add (z)
         *    -----------------/       \       ------------------
         *                              +---- o-A         result-o
         *    Add (y)                 +------ o-B               |
         *    ------------------     /         -----------------/
         *   o-A = 3     result-o --+
         *   o-B = 4           |
         *    -----------------/
         */
        root_.x = 0;
        root_.y = 0;

        // Create nodes
        x_ = dynamic_cast<AddNode *>(root_.createNode("Add", "x"));
        x_->x = 300;
        x_->y = 400;
        y_ = dynamic_cast<AddNode *>(root_.createNode("Add", "y"));
        y_->x = 350;
        y_->y = 600;
        z_ = dynamic_cast<AddNode *>(root_.createNode("Add", "z"));
        z_->x = 750;
        z_->y = 500;

        ASSERT_TRUE(x_);
        ASSERT_TRUE(y_);
        ASSERT_TRUE(z_);

        ASSERT_EQ(x_->name(), "x");
        ASSERT_EQ(y_->name(), "y");
        ASSERT_EQ(z_->name(), "z");

        EXPECT_TRUE(root_.addEdge({"x", "Result", "z", "X"}));
        EXPECT_TRUE(root_.addEdge({"y", "Result", "z", "Y"}));
    }

    protected:
    DissolveGraph root_;
    AddNode *x_{nullptr}, *y_{nullptr}, *z_{nullptr};
};
#include "base/cbor.h"
TEST_F(GraphCoreTest, Serialisation)
{
    createGraph();

    // Serialise the constructed data
    SerialisedValue serialised = root_.serialise();
    std::cout << serialised << std::endl;
    std::ofstream outfile("graphs/simple_addition_graph.cbor", std::ios::binary | std::ios::out);
    auto data = CBOR::to(serialised);
    outfile.write(reinterpret_cast<const char *>(data.data()), data.size());
    outfile.close();
    // Load in reference data and compare
    SerialisedValue contents = toml::parse("graph/simple_addition_graph.toml");
    compareToml("", serialised, contents);

    DissolveGraph copy;
    copy.deserialise(serialised);
    SerialisedValue repeat = copy.serialise();
    compareToml("", repeat, contents);
};

TEST_F(GraphCoreTest, UniqueNaming)
{
    createGraph();

    // Add nodes with duplicate name
    EXPECT_EQ(root_.createNode("Add", "x")->name(), "x01");
    EXPECT_EQ(root_.createNode("Add", "x")->name(), "x02");

    // Rename existing node
    root_.setNodeName(y_, "x");
    EXPECT_EQ(y_->name(), "x03");
    root_.setNodeName(y_, "y");
    EXPECT_EQ(y_->name(), "y");

    // Rename existing node to same name
    z_->setName("z");
    EXPECT_EQ(z_->name(), "z");
}

TEST_F(GraphCoreTest, NodeCreation)
{
    // Attempt to create a node type that doesn't exist
    EXPECT_EQ(root_.createNode("NonexistentNodeType", "Bob"), nullptr);

    // Wrong case in existing node type (should fail as createNode() defaults to requiring the strict node type)
    EXPECT_EQ(root_.createNode("add", "Bob"), nullptr);

    // Wrong case in existing node type (succeeds with non-strict type name checking)
    EXPECT_EQ(NodeRegistry::getNodeTypesFuzzy("prod")[0], "DotProduct");
}
} // namespace UnitTest
