// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "gui2/models/types.h"
#include "gui2/models/atomMesh.h"
#include "gui2/models/bondMesh.h"
#include "gui2/models/dissolveModel.h"
#include "gui2/models/graphModel.h"
#include "gui2/models/legacy/atomTypeModel.h"
#include "gui2/models/legacy/commonAngleModel.h"
#include "gui2/models/legacy/commonBondModel.h"
#include "gui2/models/legacy/commonImproperModel.h"
#include "gui2/models/legacy/commonTorsionModel.h"
#include "gui2/models/legacy/configurationModel.h"
#include "gui2/models/legacy/simpleForcefieldModel.h"
#include "gui2/models/legacy/speciesModel.h"
#include "gui2/models/nodeMessages.h"
#include "gui2/models/nodeRegistrySortFilterModel.h"
#include "gui2/models/plot/renderableModel.h"
#include <QQmlEngine>
#include <QSortFilterProxyModel>

void Types::registerDissolveQmlTypes()
{
    qmlRegisterType<DissolveModel>(PROJECT, 1, 0, "DissolveModel");
    qmlRegisterType<SpeciesModel>(PROJECT, 1, 0, "SpeciesModel");
    qmlRegisterType<ConfigurationModel>(PROJECT, 1, 0, "ConfigurationModel");
    qmlRegisterType<AtomTypeModel>(PROJECT, 1, 0, "AtomTypeModel");
    qmlRegisterType<CommonAngleModel>(PROJECT, 1, 0, "CommonAngleModel");
    qmlRegisterType<CommonBondModel>(PROJECT, 1, 0, "CommonBondModel");
    qmlRegisterType<CommonImproperModel>(PROJECT, 1, 0, "CommonImproperModel");
    qmlRegisterType<CommonTorsionModel>(PROJECT, 1, 0, "CommonTorsionModel");
    qmlRegisterType<GraphModel>(PROJECT, 1, 0, "GraphModel");
    qmlRegisterType<SimpleForcefieldModel>(PROJECT, 1, 0, "SimpleForcefieldModel");
    qmlRegisterType<NodeRegistrySortFilterModel>(PROJECT, 1, 0, "NodeRegistrySortFilterModel");
    qmlRegisterType<NodeMessages>(PROJECT, 1, 0, "NodeMessages");
    qmlRegisterType<AtomMesh>(PROJECT, 1, 0, "AtomMesh");
    qmlRegisterType<BondMesh>(PROJECT, 1, 0, "BondMesh");
    qmlRegisterType<RenderableModel>(PROJECT, 1, 0, "RenderableModel");
    qmlRegisterType<Plot1DModel>(PROJECT, 1, 0, "Plot1DModel");
}
