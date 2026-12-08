// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "meshModel.h"

double MeshModel::scale() const { return scale_; }

void MeshModel::setScale(const double scl)
{
    scale_ = scl;
    if (!positions_.empty())
        updatePositions();
}

const Configuration *MeshModel::configuration() const { return config_; }

void MeshModel::setConfiguration(const Configuration *config)
{
    if (config_ != nullptr && config_ == config)
        updatePositions();
    else
    {
        config_ = config;
        buildMesh();
    }
}

QList<QVector3D> MeshModel::positions() const { return positions_; }

QList<QVector4D> MeshModel::colours() const { return colours_; }

QList<uint> MeshModel::indexes() const { return indexes_; }

ElementColourHash MeshModel::palette() const { return mapping_; }

void MeshModel::setPalette(const ElementColourHash mapping)
{
    mapping_ = mapping;
    buildMesh();
    Q_EMIT(newConfig());
}

QColor MeshModel::defaultAtom() const { return defaultAtom_; }

void MeshModel::setDefaultAtom(const QColor color)
{
    defaultAtom_ = color;
    buildMesh();
    Q_EMIT(newConfig());
}
