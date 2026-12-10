// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "classes/empiricalFormula.h"
#include "nodes/structure/species.h"
#include "tests/testing.h"

#include <gtest/gtest.h>

TEST(SpeciesBase, SerialisationRoundTrip)
{
    for (auto speciesFile : {"bendy.toml",
                             "benzene.toml",
                             "difluorobenzene.toml",
                             "ethane.toml",
                             "geometric.toml",
                             "hexane.toml",
                             "methane.toml",
                             "methanol.toml",
                             "n2.toml",
                             "no.toml",
                             "ntf2_no_terms.toml",
                             "ntf2_torsions_only.toml",
                             "poe_torsions_only.toml",
                             "ppScaleFactorTest.toml",
                             "py4oh_impropers_only.toml",
                             "py4oh_torsions_only.toml",
                             "py5_impropers_only.toml",
                             "py5_torsions_only.toml",
                             "rings.toml",
                             "tetrahedral-argon.toml",
                             "water-dlpoly.toml",
                             "water.toml",
                             "water-with-lps.toml"})
    {
        std::cout << speciesFile << std::endl;
        SpeciesNode species(nullptr), empty(nullptr);
        species.load(std::format("species/{}.orig", speciesFile));
        UnitTest::tomlRoundTrip(species, empty);
        // std::ofstream of(std::format("species/{}", speciesFile), std::ios_base::out);
        // SerialisedValue value;
        // species.serialise("species", value);
        // of << value << std::endl;
    }
}
