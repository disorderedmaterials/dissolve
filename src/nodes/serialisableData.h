// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#pragma once

#include "base/serialiser.h"
#include "templates/algorithms.h"

// Base type for serialisable data
class SerialisableData
{
    public:
    SerialisableData(std::string_view key) : key_(key) {}
    virtual ~SerialisableData() = default;

    /*
     * Definition
     */
    protected:
    // Key for the data
    std::string key_;

    /*
     * Serialisation
     */
    public:
    // Return whether there is data to serialise
    virtual bool canSerialise() const { return false; }
    // Express as a serialised value
    virtual SerialisedValue serialise() const { return {}; }
    // Read from a serialised value
    virtual void deserialise(const SerialisedValue &origin) {}
    // Resolve named data
    virtual void resolve(const std::map<std::string, const SpeciesBaseNode *> &reachableSpecies) {}
};

// Primary type for a SerialisableClass to a specific DataClass
template <typename T> requires (Serialiser::Serialisable<T>) class SerialisableClass : public SerialisableData
{
    public:
    SerialisableClass(std::string_view key, T &value)
        requires(!is_optional<T> && std::is_base_of_v<ResolvableContext, T>)
        : SerialisableData(key), data_(value), dataResolver_(
                                                   [&](const std::map<std::string, const SpeciesBaseNode *> &reachableSpecies)
                                                   {
                                                       data_.resolve(reachableSpecies);
                                                   })
    {
    }
    SerialisableClass(std::string_view key, T &value)
    : SerialisableData(key), data_(value)
    {
    }
    ~SerialisableClass() override = default;

    /*
     * Data
     */
    protected:
    // Reference to target data
    T &data_;
    // Resolver function for data
    using DataResolver = std::function<void(const std::map<std::string, const SpeciesBaseNode *> &)>;
    DataResolver dataResolver_{[&](const std::map<std::string, const SpeciesBaseNode *> &reachableSpecies) {}};

    /*
     * Serialisation
     */
    public:
    // Return data reference
    T &data() { return data_; }
    const T &data() const { return data_; }
    // Resolve named data
    void resolve(const std::map<std::string, const SpeciesBaseNode *> &reachableSpecies) override
    {
        dataResolver_(reachableSpecies);
    }
};
