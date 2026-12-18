// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#pragma once

#include "base/messenger.h"
#include "nodes/node.h"
#include <map>
#include <memory>
#include <string>
#include <vector>

// Forward Declarations
class Edge;
class EdgeDefinition;
class InputsNode;
class OutputsNode;

// Graph
class Graph : public Node
{
    public:
    Graph(Graph *parentGraph);
    ~Graph() = default;

    /*
     * Definition
     */
    public:
    // Return type of the node
    std::string_view type() const override;
    // Return short summary of the node's purpose
    std::string_view summary() const override;

    /*
     * Processing
     */
    protected:
    // Perform processing
    NodeConstants::ProcessResult process() override;
    // Reset all progress trackers across all of the graph's child nodes
    void resetChildNodeProgressTrackers();

    public:
    // Flag that the node data needs to be updated
    void setUpdateRequired() override;

    /*
     * Inputs, Outputs, and Options
     */
    private:
    // Proxy input and output nodes
    InputsNode *proxyInputs_{nullptr};
    OutputsNode *proxyOutputs_{nullptr};

    public:
    InputsNode &proxyInputs();
    OutputsNode &proxyOutputs();

    public:
    // Add supplied proxy input, setting ownership of the parameters appropriately
    bool addProxyInput(std::shared_ptr<ParameterBase> &input, std::shared_ptr<ParameterBase> &output);
    // Add supplied proxy output, setting ownership of the parameters appropriately
    bool addProxyOutput(std::shared_ptr<ParameterBase> &input, std::shared_ptr<ParameterBase> &output);

    /*
     * Nodes and Edges
     */
    public:
    // Typedefs for Node and Edge storage
    using Nodes = std::vector<std::unique_ptr<Node>>;
    using Edges = std::vector<std::unique_ptr<Edge>>;

    protected:
    // Nodes in the graph
    Nodes nodes_;
    // Edges between nodes in the graph
    Edges edges_;

    private:
    // Get unique node name
    std::string uniqueNodeName(const Node *node, std::string_view baseName) const;

    public:
    // Create node of specified type with the name provided
    Node *createNode(std::string_view type, std::string_view name = {});
    // Add node to graph
    Node *addNode(std::unique_ptr<Node> node, std::string_view name = {});
    // Remove node from the graph
    void removeNode(Node *node);
    // Set name of specified child node
    void setNodeName(Node *node, std::string_view nodeName);
    // Add edge between nodes
    virtual bool addEdge(const EdgeDefinition &definition);
    // Remove edge between nodes
    virtual bool removeEdge(const EdgeDefinition &definition);
    bool removeEdge(Edge *edgeToRemove);
    // Find edge between nodes
    Edge *findEdge(const EdgeDefinition &definition) const;
    // Find edge between nodes based on the target node and input
    static Edge *findEdgeByTarget(const std::string &targetNode, const std::string &targetInput, const Edges &edges);
    // Find edges between nodes based on the source node and output
    static std::vector<Edge *> findEdgesBySource(const std::string &sourceNode, const std::string &sourceOutput,
                                                 const Edges &edges);
    // Return named node, if it exists
    Node *findNode(std::string_view nodeName);
    const Node *findNode(std::string_view nodeName) const;
    // Return container of nodes
    Nodes &nodes();
    // Return container of edges between nodes
    Edges &edges();
    // Return a path to this graph from the root
    std::string location() const;
    // Print as mermaid state diagram
    std::string toMermaid(int depth) const;
    friend std::ostream &operator<<(std::ostream &stream, const Graph &node);

    // Get all nodes in the graph of a given type
    template <typename T>
    std::vector<T *> findType() const
        requires(std::is_base_of_v<Node, T>)
    {
        std::vector<T *> result;
        for (auto &node : nodes_)
        {
            auto cast = dynamic_cast<T *>(node.get());
            if (cast != nullptr)
                result.push_back(cast);

            // Check for inner graphs
            Graph *as_graph = dynamic_cast<Graph *>(node.get());
            if (as_graph != nullptr)
            {
                auto inner = as_graph->findType<T>();
                result.insert(result.end(), inner.begin(), inner.end());
            }
        }
        return result;
    }

    /*
     * Serialisation
     */
    public:
    // Express as a serialisable value
    void serialise(std::string tag, SerialisedValue &destination) const override;
    // Read values from a serialisable value
    void deserialise(const SerialisedValue &origin) override;
    // Resolve internal resolvable name references with supplied data
    void resolve() override;
    // Serialise state to specified directory
    void serialiseState(std::filesystem::path directory) const override;
    // Read state from specified directory
    bool deserialiseState(std::filesystem::path directory) override;
};
