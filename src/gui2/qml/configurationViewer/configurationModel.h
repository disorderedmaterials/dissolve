// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#pragma once

#include "classes/configuration.h"
#include "nodes/graph.h"
#include "nodes/structure/configuration.h"
#include "nodes/structure/speciesBase.h"
#include <QAbstractTableModel>
#include <QModelIndex>
#include <QtQml/qqmlregistration.h>
#include <memory>
#include <qobjectdefs.h>

// List the species available to choose in this configuration
class SpeciesPickerModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QString name READ name WRITE setName NOTIFY newConfig);
    Q_PROPERTY(const SpeciesBaseNode *species READ species NOTIFY newSpecies);

    private:
    // Name of species we are viewing
    //
    // We use a string instead of an int because the user might add
    // new species and change the order
    std::string name_;
    SpeciesBaseNode *species_ = nullptr;

    public:
    Configuration *configuration;
    Q_INVOKABLE void reset();
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

    QString name() const;
    void setName(QString name);
    const SpeciesBaseNode *species() const;

    Q_SIGNALS:
    void newConfig();
    void newSpecies();
};

// List the molecules in a configurations, providing models for the atoms and bonds
class ConfigurationModel : public QObject
{
    Q_OBJECT

    Q_PROPERTY(const Configuration *configuration READ configuration NOTIFY newConfig);
    Q_PROPERTY(const QVector3D centre READ centre NOTIFY newConfig);
    Q_PROPERTY(SpeciesPickerModel *species READ species NOTIFY newConfig);

    private:
    std::unique_ptr<SpeciesPickerModel> species_ = nullptr;

    public:
    Configuration *config = nullptr;
    SpeciesPickerModel *species() const;

    void reset();

    Configuration *configuration() const;
    QVector3D centre() const;

    Q_SIGNALS:
    void newConfig();
};

// List the Configuration nodes in a graph, providing access to the
// molecule models for each configuration
class ConfigurationPickerModel : public QAbstractListModel
{
    Q_OBJECT
    // The main graph
    Q_PROPERTY(Graph *graph READ graph WRITE setGraph);
    Q_PROPERTY(QString name READ name WRITE setName);
    Q_PROPERTY(const ConfigurationModel *configuration READ configuration);
    QML_ELEMENT

    private:
    // Root graph that we pull nodes from
    Graph *root_ = nullptr;
    // Name of configuration we are viewing
    //
    // We use a string instead of an int because the user might add
    // new configuration and change the order
    std::string name_;
    ConfigurationModel configuration_;

    public:
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

    Graph *graph() const;
    void setGraph(Graph *node);

    QString name() const;
    void setName(QString name);

    Q_INVOKABLE void reset();
    const ConfigurationModel *configuration() const;
};
