// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#pragma once

#include "classes/configuration.h"
#include "nodes/graph.h"
#include "nodes/structure/configuration.h"
#include <QAbstractTableModel>
#include <QModelIndex>
#include <QtQml/qqmlregistration.h>

// List the atoms in a molecule
class MoleculeAtomsModel : public QAbstractListModel
{

    enum ConfigurationAtomsModelRoles
    {
        R = Qt::UserRole + 0,
        Element = Qt::UserRole + 1,
    };

    private:
    Molecule *mol_ = nullptr;

    public:
    MoleculeAtomsModel(Molecule *mol);
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;
    void reset();
};

Q_DECLARE_METATYPE(MoleculeAtomsModel);

// List the bonds in a molecule
class MoleculeBondsModel : public QAbstractListModel
{

    enum ConfigurationBondsModelRoles
    {
        RI = Qt::UserRole + 0,
        RJ = Qt::UserRole + 1,
    };

    private:
    Molecule *mol_ = nullptr;

    public:
    MoleculeBondsModel(Molecule *mol);
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;
    void reset();
};

Q_DECLARE_METATYPE(MoleculeBondsModel);

// List the molecules in a configurations, providing models for the atoms and bonds
class ConfigurationMoleculesModel : public QAbstractListModel
{
    Q_OBJECT

    Q_PROPERTY(const Configuration *configuration READ configuration NOTIFY newConfig);
    Q_PROPERTY(const QVector3D centre READ centre NOTIFY newConfig);

    enum ConfigurationMoleculesModelRoles
    {
        Atoms = Qt::UserRole + 0,
    };

    public:
    Configuration *config = nullptr;
    std::vector<std::shared_ptr<MoleculeAtomsModel>> atoms_;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;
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
    Q_PROPERTY(const ConfigurationMoleculesModel *molecules READ molecules);
    QML_ELEMENT

    private:
    // Root graph that we pull nodes from
    Graph *root_ = nullptr;
    // Name of configuration we are viewing
    //
    // We use a string instead of an int because the user might add
    // new configuration and change the order
    std::string name_;
    ConfigurationMoleculesModel molecules_;

    public:
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

    Graph *graph() const;
    void setGraph(Graph *node);

    QString name() const;
    void setName(QString name);

    Q_INVOKABLE void reset();
    const ConfigurationMoleculesModel *molecules() const;
};
