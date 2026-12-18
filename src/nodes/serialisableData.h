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

    protected:
    // Key for the data
    std::string key_;

    public:
    // Return the key for the data
    const std::string &key() const { return key_; }
    // Express as a serialised value
    virtual void serialise(SerialisedValue &node) const {}
    // Read from a serialised value
    virtual void deserialise(const SerialisedValue &node) {}
    // Resolve named data
    virtual void resolve(const std::map<std::string, const SpeciesBaseNode *> &reachableSpecies) {}
};

// Primary type for a SerialisableClass to a specific DataClass
template <typename T, typename... ConstructorArgs> class SerialisableClass : public SerialisableData
{
    public:
    SerialisableClass(std::string_view key, std::optional<T> &data, ConstructorArgs... args)
        : SerialisableData(key), data_(data),
          dataDeserialiser_([&](const SerialisedValue &value) { Serialiser::get(data_, {key_, value}, args...); }),
          dataResolver_(
              [&](const std::map<std::string, const SpeciesBaseNode *> &reachableSpecies)
              {
                  if (data_)
                  {
                      if constexpr (std::is_base_of_v<ResolvableContext, T>)
                          data_.resolve(reachableSpecies);
                  }
              })
    {
    }
    SerialisableClass(std::string_view key, T &data, ConstructorArgs... args)
        : SerialisableData(key), data_(data),
          dataDeserialiser_([&](const SerialisedValue &value) { Serialiser::get(data_, {key_, value}, args...); })
    {
    }
    ~SerialisableClass() override = default;

    /*
     * Data
     */
    protected:
    // Reference to target data
    T &data_;

    // Deserialiser for target data
    using DataDeserialiser = std::function<void(const SerialisedValue &value)>;
    DataDeserialiser dataDeserialiser_{[&](const SerialisedValue &value) { Serialiser::get(data_, {key_, value}); }};
    // Resolver function for data
    using DataResolver = std::function<void(const std::map<std::string, const SpeciesBaseNode *> &)>;
    DataResolver dataResolver_{[&](const std::map<std::string, const SpeciesBaseNode *> &reachableSpecies)
                               {
                                   if constexpr (std::is_base_of_v<ResolvableContext, T>)
                                       data_.resolve(reachableSpecies);
                               }};

    /*
     * Serialisation
     */
    public:
    // Return data reference
    // T &data() { return data_; }
    // const T &data() const { return data_; }
    // Express as a serialised value
    void serialise(SerialisedValue &node) const { Serialiser::put(data_, key_, node); }
    // Read from a serialised value
    void deserialise(const SerialisedValue &node) { dataDeserialiser_(node); }
    // Resolve named data
    void resolve(const std::map<std::string, const SpeciesBaseNode *> &reachableSpecies) override
    {
        dataResolver_(reachableSpecies);
    }
};
