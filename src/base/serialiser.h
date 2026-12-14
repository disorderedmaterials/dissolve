// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#pragma once

#include "templates/algorithms.h"
#include "templates/keyedVector.h"
#include "templates/orderedMap.h"
#include "templates/resolvableKeyedVector.h"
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

namespace Serialiser
{
/*
 * Serialisation
 */

/*
 * We need a way at compile time to detect all the types of smart pointer and classes for things that can be (de)serialised.
 * We'll do that with concepts requiring the presence of (de)serialise() functions in the base class, and subsequent
 * definitions of put() overloads (or type-specific ones defined below).
 */

// PODs
void put(const int &a, std::string tag, SerialisedValue &destination);
void put(const long int &a, std::string tag, SerialisedValue &destination);
void put(const double &a, std::string tag, SerialisedValue &destination);
void put(const bool &a, std::string tag, SerialisedValue &destination);
void put(const std::string_view &a, std::string tag, SerialisedValue &destination);
void put(const std::string &a, std::string tag, SerialisedValue &destination);
void put(const std::filesystem::path &a, std::string tag, SerialisedValue &destination);

// Smart Pointers
template <typename T>
concept SerialisablePointer =
    requires(const T &a, std::string tag, SerialisedValue destination) { a->serialise(tag, destination); };
template <SerialisablePointer T>
    requires(is_shared_ptr<T> || is_unique_ptr<T>)
void put(const T &a, std::string tag, SerialisedValue &destination)
{
    a->serialise(tag, destination);
}

// Class Objects
template <typename T>
concept SerialisableObject =
    requires(const T &a, std::string tag, SerialisedValue &destination) { a.serialise(tag, destination); };
template <SerialisableObject T> void put(const T &a, std::string tag, SerialisedValue &destination)
{
    a.serialise(tag, destination);
}

// Enums
template <typename E>
concept SerialisableEnum = requires(const E a) { getEnumOptions(a); };
template <SerialisableEnum E> void put(const E &a, std::string tag, SerialisedValue &destination)
{
    destination[tag] = getEnumOptions(a).serialise(a);
}

// std::vector<Serialisable>
template <typename T> void put(const std::vector<T> &v, std::string tag, SerialisedValue &destination)
{
    if (v.empty())
        return;

    destination[tag] = SerialisedValue::array_type{};
    for (const auto &item : v)
    {
        SerialisedValue temp;
        put(item, "inner", temp);
        destination[tag].push_back(temp["inner"]);
    }
}
// std::vector<T> with data extractor
template <typename T, typename Lambda>
void put(const std::vector<T> &v, std::string tag, SerialisedValue &destination, Lambda extractor)
{
    if (v.empty())
        return;

    destination[tag] = SerialisedValue::array_type{};
    for (const auto &item : v)
        destination[tag].push_back(extractor(item));
}
// std::vector<std::vector<Serialisable>>
template <typename T> void put(const std::vector<std::vector<T>> &v, std::string tag, SerialisedValue &destination)
{
    if (v.empty())
        return;

    destination[tag] = SerialisedValue::array_type{};
    for (const auto &innerVector : v)
    {
        auto inner = SerialisedValue::array_type{};
        for (const auto &innerItem : innerVector)
        {
            SerialisedValue temp;
            put(innerItem, "inner", temp);
            inner.push_back(temp["inner"]);
        }

        destination[tag].push_back(inner);
    }
}
// std::map<K, Serialisable>
template <typename K, typename V, typename Lambda = std::function<bool(const V &)>>
void put(
    const std::map<K, V> &map, std::string name, SerialisedValue &destination,
    Lambda shouldSerialise = [](const V &item) { return true; })
{
    auto hasData = false;

    SerialisedValue result;
    for (auto &[key, value] : map)
        if (shouldSerialise(value))
        {
            put(value, std::format("{}", key), result);
            hasData = true;
        }

    if (hasData)
        destination[name] = result;
}
// KeyedVector<K, Serialisable>
template <typename K, typename V, typename Lambda>
void put(
    const KeyedVector<K, V> &kv, std::string name, SerialisedValue &destination,
    Lambda keyFormatter = [](const auto &key) { return std::format("{}", key); })
{
    if (kv.size() == 0)
        return;

    SerialisedValue result;
    for (auto &[key, value] : kv)
        put(value, keyFormatter(key), result);

    destination[name] = result;
}
// ResolvableKeyedVector<K, Serialisable>
template <typename K, typename V>
void put(const ResolvableKeyedVector<K, V> &kv, std::string name, SerialisedValue &destination)
{
    if (kv.size() == 0)
        return;

    SerialisedValue result;
    for (auto &[key, value] : kv)
        put(value, std::string(key.name()), result);

    destination[name] = result;
}
// std::optional<Serialisable>
template <typename T> void put(const std::optional<T> &a, std::string name, SerialisedValue &destination)
{
    if (a)
        put(*a, name, destination);
}
// std::optional<std::vector<Serialisable>>
template <Serialisable T> void put(const std::optional<std::vector<T>> &a, std::string name, SerialisedValue &node)
{
    if (a)
        put(*a, name, node);
}

// A Serialisable is anything with a valid put() overload
template <typename T>
concept Serialisable = requires(const T &a, std::string tag, SerialisedValue &destination) { put(a, tag, destination); };

/*
 * Deserialisation
 */

// Reference to a SerialisedValue, either directly or via a named child node
class SerialisedValueRef
{
    public:
    SerialisedValueRef() = delete;
    SerialisedValueRef(const SerialisedValue &origin) : node_(origin) {}
    SerialisedValueRef(const std::string &childName, const SerialisedValue &origin) : childName_(childName), node_(origin) {}

    private:
    // Named child within root node (if applicable)
    std::string childName_;
    // Root / origin node
    const SerialisedValue &node_;

    public:
    // Return the node referenced
    const SerialisedValue &node() const { return childName_.empty() ? node_ : node_.at(childName_); }
    // Return whether the node reference is valid
    bool isValid() const { return childName_.empty() || node_.contains(childName_); }
};

/*
 * Exactly as with serialisation above, objects to be deserialised must provide a deserialise(const SerialisedValue &value)
 * function, enforced via the get() concept.
 */

// PODs and stdlib classes requiring conversion
void get(bool &a, const SerialisedValueRef &origin);
void get(int &a, const SerialisedValueRef &origin);
void get(long &a, const SerialisedValueRef &origin);
void get(float &a, const SerialisedValueRef &origin);
void get(double &a, const SerialisedValueRef &origin);
void get(std::string &a, const SerialisedValueRef &origin);
void get(std::filesystem::path &a, const SerialisedValueRef &origin);

// Smart Pointers
template <typename T>
concept DeserialisablePointer = requires(T &a, std::string tag, const SerialisedValue &origin) { a->deserialise(origin); };
template <DeserialisablePointer T> void get(T &a, const SerialisedValueRef &origin) { a->deserialise(origin.node()); }

// Class Objects
template <typename T>
concept DeserialisableObject = requires(T &a, const SerialisedValue &origin) { a.deserialise(origin); };
template <DeserialisableObject T> void get(T &a, const SerialisedValueRef &origin) { a.deserialise(origin.node()); }

// Enums (via EnumOptions)
template <typename E>
concept DeserialisableEnum = requires(E &a) { getEnumOptions(a); };
template <DeserialisableEnum E> void get(E &a, const SerialisedValueRef &origin)
{
    a = getEnumOptions(a).enumeration(origin.node().as_string());
}

// A Deserialisable is anything with a valid get() overload
template <typename T>
concept Deserialisable = requires(T &a, const SerialisedValueRef &origin) { get(a, origin); };

// Deserialise and return extracted value
template <Deserialisable T> T extracted(const SerialisedValueRef &origin)
{
    T a;
    get(a, origin);
    return a;
}
// Deserialise and return extracted value, or the default if it doesn't exist
template <Deserialisable T> T extractedOr(const SerialisedValueRef &origin, T valueIfMissing)
{
    if (origin.isValid())
    {
        T a;
        get(a, origin);
        return a;
    }

    return valueIfMissing;
}

/*
 * get()
 * Deserialise data into a variable - the source data _must_ exist
 */

// std::vector<Deserialisable> with (optional) constructor arguments for the value_type
template <Deserialisable T, class... ConstructorArgs>
void get(std::vector<T> &v, const SerialisedValueRef &origin, ConstructorArgs... args)
{
    v.clear();

    for (auto &item : origin.node().as_array())
    {
        if constexpr (is_unique_ptr<T>)
            get(v.emplace_back(std::make_unique<typename T::element_type>(args...)), item);
        else if constexpr (is_shared_ptr<T>)
            get(v.emplace_back(std::make_shared<typename T::element_type>(args...)), item);
        else
            get(v.emplace_back(args...), item);
    }
}
// std::vector<std::vector<Deserialisable>>
template <Deserialisable T, class... ConstructorArgs>
void get(std::vector<std::vector<T>> &v, const SerialisedValueRef &origin, ConstructorArgs... args)
{
    v.clear();

    for (auto &vectorItem : origin.node().as_array())
    {
        auto &innerVector = v.emplace_back(args...);
        get(innerVector, vectorItem);
    }
}
// KeyedVector<K, Deserialisable>
template <typename K, Deserialisable V, typename Lambda>
void get(KeyedVector<K, V> &kv, const SerialisedValueRef &origin, Lambda keyExtractor)
{
    kv.clear();

    for (auto &[key, value] : origin.node().as_table())
        kv.set(keyExtractor(key), extracted<V>(value));
}
// ResolvableKeyedVector<K, Deserialisable>
template <typename K, Deserialisable V> void get(ResolvableKeyedVector<K, V> &kv, const SerialisedValueRef &origin)
{
    kv.clear();

    for (auto &[key, value] : origin.node().as_table())
        kv[key] = extracted<V>(value);
}
// std::optional<Deserialisable>
template <Deserialisable T> void get(std::optional<T> &a, const SerialisedValueRef &origin)
{
    // Optionals are the exception to the "node must exist" rule for get() since it may legitimately be absent.
    if (origin.isValid())
    {
        a.emplace();
        get(*a, origin);
    }
    else
        a.reset();
}
// std::map<K, Serialisable>
template <typename K, Deserialisable V> void get(std::map<K, V> &map, const SerialisedValueRef &origin)
{
    map.clear();

    if constexpr (std::is_same_v<K, int>)
        for (auto &[key, value] : origin.node().as_table())
            map[stoi(key)] = extracted<V>(value);
    else
        for (auto &[key, value] : origin.node().as_table())
            map[key] = extracted<V>(value);
}

/*
 * maybe()
 * Deserialise data into a variable - the origin data might not exist, but this is not an error.
 */

// Direct deserialisation
template <typename T> bool maybe(T &a, const SerialisedValueRef &origin)
{
    if (origin.isValid())
    {
        get(a, origin);
        return true;
    }
    return false;
}
// ... with a lambda of some kind
template <typename T, typename Lambda> bool maybe(T &a, const SerialisedValueRef &origin, Lambda lambda)
{
    if (origin.isValid())
    {
        get(a, origin, lambda);
        return true;
    }

    return false;
}
// ... with constructor arguments
template <typename T, class... ConstructorArgs> bool maybe(T &a, const SerialisedValueRef &origin, ConstructorArgs... args)
{
    if (origin.isValid())
    {
        get(a, origin, args...);
        return true;
    }

    return false;
}

/*
 * maybeOr()
 * Deserialise data into a variable - the source data might not exist, but this is not an error, and we set the supplied
 * default value if this is the case.
 */

// Direct deserialisation
template <typename T> bool maybeOr(T &a, const SerialisedValueRef &origin, const T &valueIfMissing)
{
    if (origin.isValid())
    {
        get(a, origin);
        return true;
    }

    a = valueIfMissing;
    return false;
}

/*
 * process()
 * Process the specified data as a table, if it exists, using the supplied lambda.
 */
template <typename Lambda> void process(const SerialisedValueRef &origin, Lambda processor)
{
    if (origin.isValid())
        for (auto &&[nodeName, nodeData] : origin.node().as_table())
            processor(nodeName, nodeData);
}
} // namespace Serialiser
