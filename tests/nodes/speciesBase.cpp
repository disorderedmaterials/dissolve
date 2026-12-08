// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "classes/empiricalFormula.h"
#include "nodes/structure/species.h"
#include "tests/testing.h"

#include <gtest/gtest.h>

TEST(SpeciesBaseSerialisation, Water)
{
    SpeciesNode species(nullptr), empty(nullptr);
    species.load("species/water.toml");
    UnitTest::tomlRoundTrip(species, empty);
}
