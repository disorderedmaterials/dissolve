// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#pragma once

#include "base/serialiser.h"
#include "templates/algorithms.h"
#include "templates/resolvableKeyedVector.h"
#include <algorithm>
#include <iterator>
#include <map>

// OLD FUNCTIONS START HERE
namespace Serialiser
{
// A helper function to add elements of a ResolvableKeyedVector to a node
template <typename KeyClass, typename ValueClass>
SerialisedValue vector(const ResolvableKeyedVector<KeyClass, ValueClass> &keyedVector)
{
    SerialisedValue group;
    for (const auto &[resolvable, value] : keyedVector)
        group[std::string(resolvable.name())] = value;
    return group;
}
template <typename KeyClass, typename ValueClass, typename Lambda>
SerialisedValue vector(const ResolvableKeyedVector<KeyClass, ValueClass> &keyedVector, Lambda getInner)
{
    SerialisedValue group;
    for (const auto &[resolvable, value] : keyedVector)
        group[std::string(resolvable.name())] = getInner(value);
    return group;
}
} // namespace Serialiser

namespace Deserialiser
{
// Act over each value in a node table, if the key exists
template <typename Lambda> void map(const SerialisedValue &node, Lambda action)
{
    for (auto &[key, value] : node.as_table())
        action(key, value);
}

// Act over each value in a node table, if the key exists
template <typename Lambda> void map(const SerialisedValue &node, std::string key, Lambda action)
{
    if (!node.contains(key))
        return;

    for (auto &[subKey, value] : toml::find<SerialisedValue::table_type>(node, key))
        action(subKey, value);
}

} // namespace Deserialiser
