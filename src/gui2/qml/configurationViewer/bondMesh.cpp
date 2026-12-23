// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "bondMesh.h"
#include "nodes/structure/species.h"
void BondMesh::updatePositions(bool emits)
{
    auto center = config_->box().axisLengths();

    // We need the full C++ 23 implementation of zip to join the
    // filteredAtoms and positions, so we'll need to use regular index
    // access until then.
    auto idx = 0;
    for (auto &atom : filteredAtoms())
    {
        auto trans = atom.r() - center / 2;
        positions_[idx++] = QVector3D(trans.x, trans.y, trans.z) * scale_;
    }

    if (emits)
        Q_EMIT(newGeometry());
}

void BondMesh::buildMesh()
{
    positions_.clear();
    indexes_.clear();
    colours_.clear();

    if (config_ == nullptr)
        return;

    positions_.resize(filteredAtomCount());
    updatePositions(false);

    colours_.reserve(config_->atoms().size());

    auto idx = 0;                              // Because std::ranges::views::enumerate isn't available until C++23
    std::unordered_map<int, int> indexMapping; // Mapping from global atom index to filtered buffer index
    for (auto &atom : filteredAtoms())
    {
        indexMapping[atom.index()] = idx++;
        auto color = mapping_.value(atom.Z(), defaultAtom_);
        colours_.append(QVector4D(color.redF(), color.greenF(), color.blueF(), color.alphaF()));
    }

    bool debugToggle = true;
    for (auto &mol : config_->molecules())
    {
        if (species_ != nullptr && mol->species() != species_)
            continue;
        for (auto &bond : mol->species()->bonds())
            for (auto *atom : bond.atoms())
            {
                auto it = indexMapping.find(mol->atoms()[atom->index()]->index());
                if (it != indexMapping.end())
                    indexes_.append(it->second);
            }
    }
    Q_EMIT(newGeometry());
    Q_EMIT(newConfig());
}
