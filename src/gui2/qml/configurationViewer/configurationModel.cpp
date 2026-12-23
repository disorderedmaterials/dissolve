// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "configurationModel.h"
#include "data/elements.h"
#include "nodes/structure/configuration.h"
#include "nodes/structure/species.h"
#include "nodes/structure/speciesBase.h"
#include <QString>
#include <QVariant>
#include <QVector3D>
#include <memory>

/*
 * QAbstractItemModel overrides
 */

int ConfigurationPickerModel::rowCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent);
    if (root_ == nullptr)
        return 0;
    return root_->findType<ConfigurationNode>().size();
}

QVariant ConfigurationPickerModel::data(const QModelIndex &index, int role) const
{
    if (role != Qt::DisplayRole)
        return {};

    if (!index.isValid())
        return {};

    auto nodes = root_->findType<ConfigurationNode>();
    if (index.row() >= nodes.size())
        return {};
    return QString::fromStdString(std::string(nodes[index.row()]->name()));
}

Graph *ConfigurationPickerModel::graph() const { return root_; }

void ConfigurationPickerModel::setGraph(Graph *node)
{
    beginResetModel();
    root_ = node;
    endResetModel();
}

QString ConfigurationPickerModel::name() const { return QString::fromStdString(name_); }

void ConfigurationPickerModel::setName(QString name)
{
    name_ = name.toStdString();
    if (root_ == nullptr)
        return;
    auto nodes = root_->findType<ConfigurationNode>();
    auto it = std::find_if(nodes.begin(), nodes.end(), [this](const ConfigurationNode *x) { return x->name() == name_; });
    if (it != nodes.end())
    {
        configuration_.config = &(*it)->configuration();
        configuration_.reset();
    }
}

void ConfigurationPickerModel::reset()
{
    beginResetModel();
    configuration_.reset();
    endResetModel();
}

const ConfigurationModel *ConfigurationPickerModel::configuration() const { return &configuration_; }

void ConfigurationModel::reset()
{
    species_ = std::make_unique<SpeciesPickerModel>();
    species_->configuration = config;
    species_->reset();
    Q_EMIT(newConfig());
}

SpeciesPickerModel *ConfigurationModel::species() const
{
    if (config == nullptr)
        return nullptr;
    return species_.get();
}

Configuration *ConfigurationModel::configuration() const { return config; }

QVector3D ConfigurationModel::centre() const
{
    auto c = config->box().axisLengths() / 2;
    return QVector3D(c.x, c.y, c.z);
}

int SpeciesPickerModel::rowCount(const QModelIndex &parent) const { return configuration->speciesPopulations().size() + 1; }

QVariant SpeciesPickerModel::data(const QModelIndex &index, int role) const
{
    if (index.row() == 0)
        return "All";

    std::string key = std::string(configuration->speciesPopulations().key(index.row() - 1)->name());
    return QString::fromStdString(key);
}

void SpeciesPickerModel::reset()
{
    beginResetModel();
    endResetModel();
    Q_EMIT(newConfig());
    Q_EMIT(newSpecies());
}

QString SpeciesPickerModel::name() const { return QString::fromStdString(name_); }

const SpeciesBaseNode *SpeciesPickerModel::species() const { return species_; }

void SpeciesPickerModel::setName(QString name)
{
    name_ = name.toStdString();
    if (configuration == nullptr)
        return;
    if (name_ == "All")
    {
        species_ = nullptr;
        Q_EMIT(newSpecies());
        return;
    }

    auto &pop = configuration->speciesPopulations();

    auto it = std::find_if(pop.begin(), pop.end(), [this](const auto &kv) { return kv.first->name() == name_; });
    if (it != pop.end())
    {
        species_ = const_cast<SpeciesBaseNode *>(it->first);
        Q_EMIT(newSpecies());
    }
}
