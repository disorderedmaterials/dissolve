// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#pragma once

#include "meshModel.h"
#include <QtQml/qqmlregistration.h>
#include <qtmetamacros.h>

class AtomMesh : public MeshModel
{
    Q_OBJECT
    QML_ELEMENT

    private:
    void buildMesh() override;
    // Update positions in the existing mesh
    void updatePositions(bool emits = true) override;
};
