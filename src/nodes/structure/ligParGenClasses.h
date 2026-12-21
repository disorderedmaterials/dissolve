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
    LigParGenParser(Structure &structure, std::shared_ptr<Forcefield> &ff);
    ~LigParGenParser() = default;

    enum ChargeModel
    {
        CM1A,
        CM1A_LBCC
    };
    // Return enum option info for LigParGen charge models
    static EnumOptions<ChargeModel> chargeModel();

    private:
    // Reference to the structure object that will be written to
    Structure &structure_;
    // Reference to the forcefield object that will be written to
    std::shared_ptr<Forcefield> &ff_;
    // Path to LigParGen executable
    // const std::string &ligParGenPath_;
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
    // Set the Structure object
    bool setStructure();
    // Set the Forcefield object
    bool setForcefield();

    public:
    // Return the path to this node's LigParGen output data
    const std::optional<Utils::TempDir> &dir() const;
    // Return the path the LigParGen executable
    const std::filesystem::path &exe() const;
};

EnumOptions<LigParGenParser::ChargeModel> getEnumOptions(LigParGenParser::ChargeModel);

// XML angles

using XmlAngleData = std::tuple<std::string, std::string, std::string, double, double>;

class XmlAngles
{
    public:
    XmlAngles();

    private:
    // Angles
    std::vector<XmlAngleData> angles_;

    public:
    // Read from an XML file
    void readFile(const pugi::xml_node &);
    // Clear angles
    void clear();
    // Return number of parsed angles
    int size() const;
    // Return vector of terms
    std::vector<ForcefieldAngleTerm> toVector();
};

// XML atoms

using XmlAtomData = std::tuple<std::string, std::string, std::string, double, double, double, double>;

class XmlAtoms
{
    public:
    XmlAtoms();

    private:
    // Atoms
    std::vector<XmlAtomData> atoms_;

    public:
    // Read from an XML file
    void readFile(const pugi::xml_node &);
    // Clear atoms
    void clear();
    // Return number of parsed atoms
    int size() const;
    // Return vector of atom types
    std::vector<ForcefieldAtomType> toVector();
};

// XML bonds

using XmlBondData = std::tuple<std::string, std::string, double, double>;

class XmlBonds
{
    public:
    XmlBonds();

    private:
    // Bonds
    std::vector<XmlBondData> bonds_;

    public:
    // Read from an XML file
    void readFile(const pugi::xml_node &);
    // Clear bonds
    void clear();
    // Return number of parsed bonds
    int size() const;
    // Return vector of terms
    std::vector<ForcefieldBondTerm> toVector();
};

// XML impropers

using XmlImproperData = std::tuple<std::string, std::string, std::string, std::string, double, double, double, double, int, int,
                                   int, int, double, double, double, double>;

class XmlImpropers
{
    public:
    XmlImpropers();

    private:
    // Impropers
    std::vector<XmlImproperData> impropers_;

    public:
    // Read from an XML file
    void readFile(const pugi::xml_node &);
    // Clear impropers
    void clear();
    // Return number of parsed impropers
    int size() const;
    // Return vector of terms
    std::vector<ForcefieldImproperTerm> toVector();
};

// XML torsions

using XmlTorsionData = std::tuple<std::string, std::string, std::string, std::string, double, double, double, double, int, int,
                                  int, int, double, double, double, double>;

class XmlTorsions
{
    public:
    XmlTorsions();

    private:
    // Torsions
    std::vector<XmlTorsionData> torsions_;

    public:
    // Read from an XML file
    void readFile(const pugi::xml_node &);
    // Clear torsions
    void clear();
    // Return number of parsed torsions
    int size() const;
    // Return vector of terms
    std::vector<ForcefieldTorsionTerm> toVector();
};

// XML tree

class XmlTreeIndex
{
    private:
    int row_, column_;
    pugi::xml_node node_;

    public:
    XmlTreeIndex(int row, int column, pugi::xml_node node);
    XmlTreeIndex() = default;
};

class XmlTree
{
    private:
    pugi::xml_node root_;
    XmlTreeIndex rootIndex_;
    XmlAtoms atoms_;
    XmlBonds bonds_;
    XmlAngles angles_;
    XmlTorsions torsions_;
    XmlImpropers impropers_;
    std::string name_;

    public:
    // Read from an XML file
    void readFile(const pugi::xml_node &);
    // Atoms
    const XmlAtoms &atoms() const;
    // Bonds
    const XmlBonds &bonds() const;
    // Angles
    const XmlAngles &angles() const;
    // Torsions
    const XmlTorsions &torsions() const;
    // Impropers
    const XmlImpropers &impropers() const;

    public:
    XmlTree();

    // Return the parsed forcefield
    std::shared_ptr<Forcefield_XML> toForcefield();
    // Set the name of the tree
    void setName(std::string name);
    // Reset
    void resetXml();
};