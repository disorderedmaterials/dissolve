// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#pragma once

#include "templates/orderedMap.h"
#include <toml.hpp>
#include <vector>

struct wo_comment_config
{
    using comment_type = toml::discard_comments;

    using boolean_type = bool;
    using integer_type = std::int64_t;
    using floating_type = double;
    using string_type = std::string;

    template <typename T> using array_type = std::vector<T>;
    template <typename K, typename T> using table_type = dissolve::OrderedMap<K, T>;

    static toml::result<integer_type, toml::error_info> parse_int(const std::string &str, const toml::source_location src,
                                                                  const std::uint8_t base)
    {
        return toml::read_int<integer_type>(str, src, base);
    }

    static toml::result<floating_type, toml::error_info> parse_float(const std::string &str, const toml::source_location src,
                                                                     const bool is_hex)
    {
        return toml::read_float<floating_type>(str, src, is_hex);
    }
};

// The type we use for the nodes of our serialisation tree
using SerialisedValue = toml::basic_value<wo_comment_config>;

namespace Serialisable
{

using array = toml::array;
using table = toml::table;

void serialiseOnto(int a, std::string tag, SerialisedValue &target);
void serialiseOnto(double a, std::string tag, SerialisedValue &target);
void serialiseOnto(std::string_view a, std::string tag, SerialisedValue &target);
void serialiseOnto(std::string a, std::string tag, SerialisedValue &target);
} // namespace Serialisable

namespace Deserialisable
{

class SerialisedValueRef
{
    public:
    SerialisedValueRef() = delete;
    SerialisedValueRef(const SerialisedValue &source) : node_(source) {}
    SerialisedValueRef(const SerialisedValue &source, const std::string &childName) : node_(source), childName_(childName) {}

    private:
    // Root / source node
    const SerialisedValue &node_;
    // Named child within root node (if applicable)
    std::string childName_;

    public:
    // Return the node referenced
    const SerialisedValue &node() const { return childName_.empty() ? node_ : node_.at(childName_); }
    // Return whether the node reference is valid
    bool isValid() const { return childName_.empty() || node_.contains(childName_); }
};

void deserialiseFrom(bool &a, const SerialisedValueRef &source);
void deserialiseFrom(int &a, const SerialisedValueRef &source);
void deserialiseFrom(long &a, const SerialisedValueRef &source);
void deserialiseFrom(float &a, const SerialisedValueRef &source);
void deserialiseFrom(double &a, const SerialisedValueRef &source);
void deserialiseFrom(std::string &a, const SerialisedValueRef &source);
} // namespace Deserialisable
