// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "kernels/base.h"
#include "classes/potentialMap.h"
#include "nodes/structure/configuration.h"

KernelBase::KernelBase(const Box &box, const PotentialMap &potentialMap) : potentialMap_(potentialMap), box_(box)
{
    cutoffDistanceSquared_ = PairPotential::range() * PairPotential::range();
}
