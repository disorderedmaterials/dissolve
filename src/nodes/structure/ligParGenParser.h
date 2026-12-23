// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#pragma once

#include "base/applicative.h"
#include "base/enumOptions.h"
#include "classes/structure.h"
#include "data/ff/atomType.h"
#include "data/ff/bondTerm.h"
#include "data/ff/improperTerm.h"
#include "data/ff/torsionTerm.h"
#include "data/ff/xml/base.h"
#include "utils/temp.h"
#include <filesystem>
#include <map>
#include <memory>
#include <pugixml.hpp>
#include <tuple>
#include <vector>

class LigParGenParser
{
    using ParsedStructureAtom = std::tuple<std::string, Vector3, int, std::vector<int>>;

    public:
    LigParGenParser() = default;
    ~LigParGenParser() = default;

    enum ChargeModel
    {
        CM1A,
        CM1A_LBCC
    };
    // Return enum option info for LigParGen charge models
    static EnumOptions<ChargeModel> chargeModel();

    private:
    // Structure object that will be written to
    Structure structure_;
    // Forcefield object that will be written to
    Forcefield ff_;
    // Set of existing lpg output directory names
    inline static std::set<std::string> lpgOutputDirs_;
    // Output directory for this node
    std::optional<Utils::TempDir> dir_;
    // Path to the LigParGen executable
    std::filesystem::path ligParGenExe_{"ligpargen"};

    public:
    // Parse the ligpargen command
    bool parse(std::string cmd);
    // Initialise the parser
    bool initialise(std::string root);

    private:
    // Find the LigParGen executable, appending the root path to the exe if supplied, else we assume ligpargen is in the PATH
    bool findExe(std::string root);
    // Initialise the node's output directory references
    bool initialiseOutputDirectory();
    // Parse a LigParGen output XYZ structure block
    Parsers::Parser<std::tuple<int, std::vector<ParsedStructureAtom>>> structureBlock();
    // Parse a LigParGen output XYZ structure atom
    Parsers::Parser<ParsedStructureAtom> structureAtom();
    // Read structure from the XYZ file
    bool xyzToStructure(std::istream &input);
    // Read forcefield from the specified xml document
    bool xmlToForcefield(const pugi::xml_node &root);
    // Set the Structure object
    bool setStructure();
    // Set the Forcefield object
    bool setForcefield();

    public:
    // Return the structure
    const Structure &structure() const;
    // Return the forcefield
    const Forcefield &ff() const;
    // Return the path to this node's LigParGen output data
    const std::optional<Utils::TempDir> &dir() const;
    // Return the path the LigParGen executable
    const std::filesystem::path &exe() const;
};

EnumOptions<LigParGenParser::ChargeModel> getEnumOptions(LigParGenParser::ChargeModel);