// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#pragma once

#include "base/serialiser.h"
#include "classes/pairPotential.h"
#include "nodes/edge.h"
#include "nodes/graph.h"
#include "templates/doubleKeyedMap.h"
#include <filesystem>

// Forward declarations
class ConfigurationNode;
class EnergyKernel;
class ForceKernel;
class PotentialMap;

// Main Dissolve Node
class DissolveGraph : public Graph
{
    public:
    DissolveGraph();
    ~DissolveGraph() = default;

    /*
     * Definition (Virtuals)
     */
    public:
    // Return node name
    std::string_view name() const override;
    // Return type of the node
    std::string_view type() const override;
    // Return short summary of the node's purpose
    std::string_view summary() const override;

    /*
     * Data
     */
    private:
    // Current project folder location
    std::filesystem::path projectFolder_;

    public:
    // Create new project folder
    std::optional<std::string> createProject(const std::filesystem::path &path);
    // Open existing project
    bool openProject(const std::filesystem::path &path);
    // Save input file
    bool saveInputFile(bool isAutoSave = false) const;
    // Return the DissolveGraph pointer
    DissolveGraph *dissolveGraph() override;

    /*
     * OLD BEGINS HERE
     */
    private:
    // Current input file
    std::filesystem::path inputFile_;
    // Filename of current restart directory
    std::string restartDirectoryName_;
    // Frequency at which to write restart directory
    int restartDirectoryFrequency_{10};

    public:
    // Return current input file
    std::filesystem::path inputFile() const;
    // Load TOML input file
    std::optional<std::string> loadTOML(std::filesystem::path filePath);
    // Save TOML input file
    bool saveTOML(std::string_view filename) const;
    // Set frequency with which to write various iteration data
    void setRestartDirectoryFrequency(int n);
    // Return frequency with which to write restart directory
    int restartDirectoryFrequency() const;
    /*
     * OLD ENDS HERE
     */

    /*
     * Pair Potentials, Energy and Forces
     */
    private:
    // Whether pair potentials are updated automatically through combination rules
    bool useCombinationRules_{true};
    // Generated pair potentials
    DoubleKeyedMap<PairPotential> pairPotentials_{true};
    // Defined pair potential overrides
    std::vector<std::unique_ptr<PairPotentialOverride>> pairPotentialOverrides_;

    private:
    // Apply relevant overrides to the specified pair potential
    void applyPairPotentialOverrides(PairPotential &pot);
    // Update specified pair potential
    void updatePairPotential(const AtomType &i, const AtomType &j);

    public:
    // Set whether pair potentials are updated automatically through combination rules
    void setUseCombinationRules(bool b);
    // Return whether pair potentials are updated automatically through combination rules
    bool useCombinationRules() const;
    // Clear all pair potentials
    void clearPairPotentials();
    // Access a pair potential
    PairPotential &pairPotential(const AtomType *at1, const AtomType *at2) override;
    // Ensure that the specified Configuration has updated type indexing, cells etc.
    void updateIndexingAndCells(ConfigurationNode *cfg) const;
    // Create new pair potential override
    PairPotentialOverride *addPairPotentialOverride(
        std::string_view matchI = "", std::string_view matchJ = "",
        PairPotentialOverride::PairPotentialOverrideType overrideType = PairPotentialOverride::PairPotentialOverrideType::Off,
        const InteractionPotential<Functions1D> &potential = {});
    // Return defined pair potential overrides
    std::vector<std::unique_ptr<PairPotentialOverride>> &pairPotentialOverrides();
    const std::vector<std::unique_ptr<PairPotentialOverride>> &pairPotentialOverrides() const;
    // Create an energy kernel suitable for the supplied Configuration
    std::unique_ptr<EnergyKernel> createEnergyKernel(ConfigurationNode *cfg);
    // Create a force kernel suitable for the supplied Configuration
    std::unique_ptr<ForceKernel> createForceKernel(ConfigurationNode *cfg);

    /*
     * Serialisation
     */
    private:
    // Express pair potentials as a serialisable value
    SerialisedValue serialisePairPotentials() const;
    // Read pair potentials from a serialisable value
    void deserialisePairPotentials(const SerialisedValue &node);

    public:
    // Return as a serialisable value
    SerialisedValue serialise() const;
    // Read values from a serialisable value
    void deserialise(const SerialisedValue &origin) override;
};
