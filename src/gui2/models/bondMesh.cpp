// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "gui2/models/bondMesh.h"
#include "nodes/structure/speciesBase.h"

double BondMesh::scale() const { return scale_; }

void BondMesh::setScale(const double scl)
{
    scale_ = scl;
    buildMesh();
}

const ConfigurationNode *BondMesh::configuration() const { return configuration_; }

void BondMesh::setConfiguration(const ConfigurationNode *config)
{
    if (configuration_ != nullptr && configuration_ == config)
        updatePositions();
    else
    {
        configuration_ = config;
        buildMesh();
    }
}

void BondMesh::updatePositions(bool emits)
{
    auto center = configuration_->box().axisLengths();

    for (auto &&[atom, pos] : zip(configuration_->atoms(), positions_))
    {
        auto trans = atom.r() - center / 2;
        pos = QVector3D(trans.x, trans.y, trans.z) * scale_;
    }
    if (emits)
        Q_EMIT(newGeometry());
}

void BondMesh::buildMesh()
{
    positions_.clear();
    indexes_.clear();
    colours_.clear();

    if (configuration_ == nullptr)
        return;

    positions_.resize(configuration_->atoms().size());
    updatePositions(false);

    colours_.reserve(configuration_->atoms().size());
    for (auto &atom : configuration_->atoms())
    {
        if (atom.Z() == Elements::C)
            colours_.append(QVector4D(0.0, 1.0, 0.0, 1.0));
        else
            colours_.append(QVector4D(1.0, 1.0, 1.0, 1.0));
    }

    for (auto &mol : configuration_->molecules())
        for (auto &bond : mol->species()->bonds())
            for (auto *atom : bond.atoms())
                indexes_.append(mol->atoms()[atom->index()]->index());
    Q_EMIT(newGeometry());
    Q_EMIT(newConfig());
}

QList<QVector3D> BondMesh::positions() const { return positions_; }

QList<QVector4D> BondMesh::colours() const { return colours_; }

QList<uint> BondMesh::indexes() const { return indexes_; }
