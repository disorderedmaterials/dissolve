// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#pragma once
#include "classes/configurationAtom.h"
#include "configurationModel.h"
#include "elementColourModel.h"
#include <QColor>
#include <QList>
#include <QQuick3DGeometry>
#include <QVector3D>
#include <ranges>

class MeshModel : public QObject
{
    Q_OBJECT
    Q_PROPERTY(const Configuration *configuration READ configuration WRITE setConfiguration);
    Q_PROPERTY(const SpeciesBaseNode *species READ species WRITE setSpecies);
    Q_PROPERTY(QList<QVector3D> positions READ positions NOTIFY newGeometry)
    Q_PROPERTY(QList<QVector4D> colours READ colours NOTIFY newConfig)
    Q_PROPERTY(QList<uint> indexes READ indexes NOTIFY newConfig)
    Q_PROPERTY(double scale READ scale WRITE setScale)
    Q_PROPERTY(ElementColourHash palette READ palette WRITE setPalette NOTIFY newColours);
    Q_PROPERTY(QColor defaultAtom READ defaultAtom WRITE setDefaultAtom NOTIFY newColours);

    protected:
    /* Iterate through the atoms that pass the active filters.

       Currently, the only available filter is matching against a
       specific species, but more may be added in the future
       (e.g. looking for a specific atom type).  This exists in the
       header file entirely because the return type is too unwieldy to
       declare by hand, so I used an auto declaration.*/
    auto filteredAtoms() const
    {
        return config_->atoms() | std::views::filter([this](const auto &atom)
                                                     { return species_ == nullptr || atom.molecule()->species() == species_; });
    }
    // The number of filtered atoms
    int filteredAtomCount() const;
    // The default atom colour
    QColor defaultAtom_ = QColor(Qt::GlobalColor::white);
    // The configuration which holds our bonds
    const Configuration *config_;
    // The species on which to focus (use nullptr to view all species)
    const SpeciesBaseNode *species_ = nullptr;
    // Mapping between elements and colours
    ElementColourHash mapping_;
    // Mesh vertices as list of x, y, z
    QList<QVector3D> positions_;
    // Vertex colours as RGBA.  Color 0 is black and 1 is white.
    // Alpha 0 is transparent and Alpha 1 is opaque
    QList<QVector4D> colours_;
    // Connections between vertices.  Each non-overlapping triplet of
    // indices are the corners of a triangle
    QList<uint> indexes_;
    // Scaline to magnify the mesh
    double scale_;
    // Create the mesh for a new configuration
    virtual void buildMesh() {}
    // Update positions in the existing mesh
    virtual void updatePositions(bool emits = true) {}

    public:
    const Configuration *configuration() const;
    void setConfiguration(const Configuration *config);
    const SpeciesBaseNode *species() const;
    void setSpecies(const SpeciesBaseNode *config);

    double scale() const;
    void setScale(const double scl);
    // Return the palette of the colours
    ElementColourHash palette() const;
    // Update the palette of the colours
    void setPalette(const ElementColourHash mapping);
    QColor defaultAtom() const;
    void setDefaultAtom(const QColor color);

    QList<QVector3D> positions() const;
    QList<uint> indexes() const;
    QList<QVector4D> colours() const;

    Q_SIGNALS:
    void newGeometry();
    void newConfig();
    void newColours();
};
