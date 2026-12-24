// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "nodes/dissolve.h"
#include "nodes/registry.h"
#include "nodes/structure/forcefieldFromSMILES.h"
#include "nodes/structure/forcefieldFromStructure.h"
#include "tests/testGraph.h"
#include "tests/testing.h"
#include "utils/temp.h"
#include <cstdlib>
#include <gtest/gtest.h>

namespace UnitTest
{
class MockLigParGen
{
    public:
    MockLigParGen(std::string testMol) : testMol_(testMol)
    {
        // Compile a mock LigParGen executable and add to PATH
        writeCMakeLists();
        writeSource();
        auto buildDir = static_cast<std::string>(mockExeDir_);
        auto binDir = mockExeDir_ / std::filesystem::path("bin");
        std::filesystem::create_directory(binDir);
        compileCmd_ = std::format(
            "cmake -S \"{0}\" -B \"{0}\" -DCMAKE_RUNTIME_OUTPUT_DIRECTORY=\"{0}/bin\" && cmake --build \"{0}\"", buildDir);
        ligParGenPath_ = binDir.string();
#if _WIN32
        ligParGenPath_ = ligParGenPath_ + "\\Debug";
#endif
    }

    private:
    // Write the CMakeLists.txt
    void writeCMakeLists()
    {
        auto path = static_cast<std::string>(mockExeDir_) + +"/CMakeLists.txt";
        std::ofstream cmakeLists(path);
        if (!cmakeLists.is_open())
            cmakeLists.open(path);
        cmakeLists << "cmake_minimum_required(VERSION 3.8)\n"
                   << "project(ligpargen)\n"
                   << "add_executable(ligpargen mockLigParGen.cpp)\n"
                   << "if (CMAKE_VERSION VERSION_GREATER 3.12)\n"
                   << "set_property(TARGET ligpargen PROPERTY CXX_STANDARD 20)\n"
                   << "endif()";
        cmakeLists.close();
    }
    // Write the source .cpp file
    void writeSource()
    {
        auto path = static_cast<std::string>(mockExeDir_) + "/mockLigParGen.cpp";
        std::ofstream lpgSource(path);
        if (!lpgSource.is_open())
            lpgSource.open(path);
        auto xyzSourcePath = std::filesystem::absolute("xyz/ligParGen/" + testMol_ + ".tinker.xyz");
        auto xyzDestPath = "std::string(argv[argc - 1]) + \"/MOL.tinker.xyz";
        auto xmlSourcePath = std::filesystem::absolute("xml/ligParGen/" + testMol_ + ".openmm.xml");
        auto xmlDestPath = "std::string(argv[argc - 1]) + \"/MOL.openmm.xml";
        lpgSource << "#include <iostream>\n"
                  << "#include <filesystem>\n"
                  << "int main(int argc, char *argv[])\n"
                  << "{\n"
                  << "for (int i = 0; i < argc; ++i)\n"
                  << "  std::cout << \"Argument \" << i << \": \" << std::string(argv[i]) << std::endl;\n"
                  << "if (std::string(argv[argc-1]) == \"--version\") { return 0; }\n"
                  << "auto xyzSourcePath = " << xyzSourcePath << ";\n"
                  << "std::cout << \"Copying LigParGen output tinker.xyz from \" << xyzSourcePath << \" to location \" << "
                     "std::string(argv[argc - 1]) << std::endl;\n"
                  << "if (!std::filesystem::exists(" << xyzDestPath << "\"))\n"
                  << "  std::filesystem::copy(xyzSourcePath, " << xyzDestPath << "\");\n"
                  << "auto xmlSourcePath = " << xmlSourcePath << ";\n"
                  << "std::cout << \"Copying LigParGen output openmm.xml from \" << xmlSourcePath << \" to location \" << "
                     "std::string(argv[argc - 1]) << std::endl;\n"
                  << "if (!std::filesystem::exists(" << xmlDestPath << "\"))\n"
                  << "  std::filesystem::copy(xmlSourcePath, " << xmlDestPath << "\");\n"
                  << "return 0;\n"
                  << "}\n";
        lpgSource.close();
    }

    public:
    // Compile the mock executable
    bool compile()
    {
        auto absPath = std::filesystem::absolute(static_cast<std::filesystem::path>(mockExeDir_));
        std::cout << "Compiling mock ligpargen... build directory: " << absPath << std::endl;
        std::cout << "Compiled with commands: " << compileCmd_ << std::endl;
        return std::system(compileCmd_.c_str()) == 0;
    }
    // Return the resulting path to the executable
    const std::string &ligParGenPath() const { return ligParGenPath_; }

    protected:
    // Resulting path to the executable
    std::string ligParGenPath_;
    // Temporary directory to the mock LigParGen build
    Utils::TempDir mockExeDir_{"MOCK_LIGPARGEN", true};
    // Name of the molecule being modelled
    std::string testMol_;
    // System compile command to be performed
    std::string compileCmd_;
};

TEST(LigParGenNodeTest, FromSmiles)
{
    // Set up the test graph, using the molecule caffeine as an example
    TestGraph testGraph;
    testGraph.createNode("ForcefieldFromSMILES", "fromSMILES");
    auto smilesNode = static_cast<ForcefieldFromSMILESNode *>(testGraph.findNode("fromSMILES"));
    smilesNode->setInput("SMILES", std::string("Cn1cnc2n(C)c(=O)n(C)c(=O)c12"));

    // Compile the mock ligpargen executable and run the node
    MockLigParGen mockLigParGen("caffeine");
    ASSERT_TRUE(mockLigParGen.compile());

    smilesNode->setOption("LigParGenPath", mockLigParGen.ligParGenPath());

    ASSERT_FALSE(smilesNode->run() == NodeConstants::ProcessResult::Failed);
    const auto parsedStructure = smilesNode->structure();
    const auto parsedFF = smilesNode->forcefield();

    // Check that a structure has been created with the expected number of atoms
    ASSERT_EQ(parsedStructure.nAtoms(), 24);

    // Check that a forcefield has been created with the expected number of atom types
    ASSERT_EQ(parsedFF.nAtomTypes(), 24);

    // Run a second time to check that the output dir with contant name is properly cleaned up afterwards
    smilesNode->setUpdateRequired();
    ASSERT_FALSE(smilesNode->run() == NodeConstants::ProcessResult::Failed);
}

TEST(LigParGenNodeTest, FromStructure)
{
    // Set up the test graph, using the molecule caffeine as an example
    TestGraph testGraph;
    testGraph.createNode("FromStructure", "fromStructure");

    // Import structure from .xyz and input to LigParGen
    testGraph.createNode("ImportXYZStructure", "import");
    const std::string xyzPath = "xyz/ligParGen/caffeine.xyz";
    ASSERT_TRUE(testGraph.findNode("import")->setOption("FilePath", std::filesystem::path(xyzPath)));
    ASSERT_TRUE(testGraph.addEdge({"import", "Structure", "fromStructure", "Structure"}));
    auto structureNode = static_cast<FromStructureNode *>(testGraph.findNode("fromStructure"));

    // Compile the mock ligpargen executable and run the node
    MockLigParGen mockLigParGen("caffeine");
    ASSERT_TRUE(mockLigParGen.compile());

    structureNode->setOption("LigParGenPath", mockLigParGen.ligParGenPath());

    ASSERT_FALSE(structureNode->run() == NodeConstants::ProcessResult::Failed);
    const auto parsedStructure = structureNode->structure();
    const auto parsedFF = structureNode->forcefield();

    // Check that a structure has been created with the expected number of atoms
    ASSERT_EQ(parsedStructure.nAtoms(), 24);

    // Check that a forcefield has been created with the expected number of atom types
    ASSERT_EQ(parsedFF.nAtomTypes(), 24);

    // Run a second time to check that the output dir with contant name is properly cleaned up afterwards
    structureNode->setUpdateRequired();
    ASSERT_FALSE(structureNode->run() == NodeConstants::ProcessResult::Failed);
}
} // namespace UnitTest
