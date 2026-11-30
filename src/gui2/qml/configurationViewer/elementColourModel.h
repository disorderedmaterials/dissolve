// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#pragma once

#include "data/elements.h"
#include <QAbstractListModel>
#include <QColor>
#include <QHash>
#include <QtQml/qqmlregistration.h>
#include <qtmetamacros.h>

using ElementColourHash = QHash<Elements::Element, QColor>;

class ElementColourModel : public QAbstractListModel
{
    Q_OBJECT

    Q_PROPERTY(ElementColourHash colours READ colours NOTIFY newColours);

    QML_ELEMENT

    public:
    ElementColourHash colours_ = {{Elements::C, QColor(Qt::GlobalColor::cyan)}};

    enum Roles
    {
        Element,
        Colour
    };

    // Return the hash of the colours
    ElementColourHash colours() const;
    // Return number of parameters (required by QAbstractListModel)
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    // Access edge by QModelIndex.  The correct role can be found in the roleNames function.
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    // Update parameter info
    bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;
    // Return the mapping between role index and QML value name.  This is required by QAbstractListModel
    QHash<int, QByteArray> roleNames() const override;
    bool insertRows(int row, int count, const QModelIndex &parent) override;
    bool removeRows(int row, int count, const QModelIndex &parent) override;

    Q_SIGNALS:
    void newColours();
};
