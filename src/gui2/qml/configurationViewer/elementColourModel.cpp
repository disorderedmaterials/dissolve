// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "elementColourModel.h"
#include "base/messenger.h"
#include <QColor>
#include <QVariant>
#include <iterator>

ElementColourHash ElementColourModel::colours() const { return colours_; }

// Return number of parameters (required by QAbstractListModel)
int ElementColourModel::rowCount(const QModelIndex &parent) const { return colours_.size(); }
// Access edge by QModelIndex.  The correct role can be found in the roleNames function.
QVariant ElementColourModel::data(const QModelIndex &index, int role) const
{
    auto row = index.row();
    if (row > colours_.size())
        return {};

    auto it = colours_.keyValueBegin();
    std::advance(it, row);

    switch (role - Qt::UserRole)
    {
        case Roles::Element:
            return QString::fromStdString(std::string(Elements::name(it->first)));
        case Roles::Symbol:
            return QString::fromStdString(std::string(Elements::symbol(it->first)));
        case Roles::Colour:
            return it->second;
        default:
            return {};
    }
}
// Update parameter info
bool ElementColourModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    auto row = index.row();
    if (row > colours_.size())
        return {};

    auto it = colours_.keyValueBegin();
    std::advance(it, row);

    switch (role - Qt::UserRole)
    {
        case Roles::Colour:
            it->second = value.value<QColor>();
            Q_EMIT(dataChanged(index, index));
            Q_EMIT(newColours());
            return true;
        case Roles::Element:
            return true;
    }

    return false;
}

// Return the mapping between role index and QML value name.  This is required by QAbstractListModel
QHash<int, QByteArray> ElementColourModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[Qt::UserRole + (int)Roles::Colour] = "colour";
    roles[Qt::UserRole + (int)Roles::Element] = "element";
    roles[Qt::UserRole + (int)Roles::Symbol] = "symbol";
    return roles;
}

void ElementColourModel::append(QString element, QColor colour)
{
    beginResetModel();
    colours_.insert(Elements::element(element.toStdString()), colour);
    endResetModel();
    Q_EMIT(newColours());
}

void ElementColourModel::remove(QString element)
{
    auto el = colours_.find(Elements::element(element.toStdString()));
    int row = 0;
    auto it = colours_.begin();
    for (; it != el; ++it)
        row++;
    beginRemoveRows({}, row, row);
    colours_.erase(it);
    endRemoveRows();
    Q_EMIT(newColours());
}
