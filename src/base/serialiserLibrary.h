// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#pragma once

#include "base/serialiser.h"
#include "templates/algorithms.h"
#include "templates/resolvableKeyedVector.h"
#include <algorithm>
#include <iterator>
#include <map>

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
