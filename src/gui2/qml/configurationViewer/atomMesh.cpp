// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "atomMesh.h"
#include "data/elements.h"
#include "nodes/structure/species.h"
#include <ranges>

void AtomMesh::updatePositions(bool emits)
{
    auto center = config_->box().axisLengths();

    const double offset = 0.1;
    auto pos = 0;
    for (const auto &atom : config_->atoms())
    {
        auto trans = atom.r() - center / 2;

        for (auto xs = 0; xs < 2; ++xs)
            for (auto ys = 0; ys < 2; ++ys)
                for (auto zs = 0; zs < 2; ++zs)
                    positions_[pos++] = QVector3D(trans.x + offset * (2 * xs - 1), trans.y + offset * (2 * ys - 1),
                                                  trans.z + offset * (2 * zs - 1)) *
                                        scale_;
    }
    if (emits)
        Q_EMIT(newGeometry());
}

void AtomMesh::buildMesh()
{
    positions_.clear();
    indexes_.clear();
    colours_.clear();

    if (config_ == nullptr)
        return;

    std::vector<std::tuple<int, int, int>> faces = {
        {0, 1, 2}, {2, 1, 3}, // -x face
        {4, 6, 5}, {5, 6, 7}, // +x face

        {0, 4, 1}, {1, 4, 5}, // -y face
        {2, 3, 6}, {3, 7, 6}, // +y face

        {0, 2, 4}, {4, 2, 6}, // -z face
        {3, 1, 5}, {3, 5, 7}, // +z face
    };

    positions_.resize(config_->atoms().size() * 8);
    updatePositions(false);

    auto at = 0; // atom count
    for (const auto &atom :
         config_->atoms() | std::views::filter([this](const auto &atom)
                                               { return species_ == nullptr || atom.molecule()->species() == species_; }))
    {
        for (auto &[i, j, k] : faces)
        {
            indexes_.append(8 * at + i);
            indexes_.append(8 * at + j);
            indexes_.append(8 * at + k);
        }

        auto color = mapping_.value(atom.Z(), defaultAtom_);
        for (auto i = 0; i < 8; ++i)
            colours_.append(QVector4D(color.redF(), color.greenF(), color.blueF(), color.alphaF()));

        ++at;
    }
    Q_EMIT(newGeometry());
    Q_EMIT(newConfig());
}
