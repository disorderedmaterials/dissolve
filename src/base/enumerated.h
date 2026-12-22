// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#pragma once

#include "base/serialiser.h"
#include "base/sysFunc.h"
#include "templates/algorithms.h"
#include <string>

// EnumeratedBase
class EnumeratedBase
{
    public:
    virtual ~EnumeratedBase() = default;

    protected:
    // Vector of keywords and descriptions only
    std::vector<std::pair<std::string, std::string>> texts_;

    // Return vector of keywords and descriptions only
    const std::vector<std::pair<std::string, std::string>> &texts() const;
    // Set from keyword
    virtual bool setKeyword(std::string keyword) = 0;
    // Get current keyword
    virtual std::string getKeyword() const = 0;
};

template <class E> class EnumeratedData
{
    public:
    using Options = std::vector<std::tuple<E, std::string, std::string>>;
    EnumeratedData(const Options &options, E defaultValue) : options_(options), defaultValue_(defaultValue) {}

    protected:
    // Options data
    Options options_;
    // Default value
    E defaultValue_;
};

// Enumerated
template <class E> class Enumerated : public EnumeratedData<E>, EnumeratedBase
{
    public:
    Enumerated() : Enumerated(EnumeratedData<E>::defaultValue_) {}
    Enumerated(E value) : EnumeratedData<E>(getEnumeratedOptions(value_)), value_(value)
    {
        for (auto &[en, keyword, description] : EnumeratedData<E>::options_)
        {
            forward_[en] = keyword;
            reverse_[keyword] = en;
            texts_.push_back({keyword, description});
        }
    }
    virtual ~Enumerated() = default;
    bool operator==(E value) { return value_ == value; }

    /*
     * Option Data
     */
    private:
    // Current value
    E value_;
    // Forward map of E -> keyword
    std::map<E, std::string> forward_;
    // Reverse map of keyword -> E
    std::map<std::string, E> reverse_;

    public:
    // Return current value
    E value() const { return value_; }
    // Return whether specified option keyword is valid
    bool isValid(std::string_view keyword) const { return reverse_.contains(std::string(keyword)); }

    /*
     * Set / Get
     */
    public:
    // Set from keyword
    bool setKeyword(std::string keyword) override
    {
        if (reverse_.contains(keyword))
        {
            value_ = reverse_[keyword];
            return true;
        }

        return false;
    }
    // Get current keyword
    std::string getKeyword() const override { return forward_.at(value_); }

    /*
     * Serialisation
     */
    public:
    // Express as a serialisable value
    void serialise(std::string tag, SerialisedValue &destination) const { destination[tag] = getKeyword(); }
    // Read values from a serialisable value
    void deserialise(const SerialisedValue &origin) { setKeyword(origin.as_string()); }
};
