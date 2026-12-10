// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#pragma once

#include "base/messenger.h"
#include "base/serialiser.h"
#include "base/sysFunc.h"
#include "templates/algorithms.h"
#include <string>
#include <vector>

// Interaction Potential Storage
template <class Functions> class InteractionPotential
{
    public:
    InteractionPotential(std::optional<typename Functions::Form> form = {})
    {
        if (form)
            setForm(*form);
    };
    InteractionPotential(typename Functions::Form form, std::string_view params)
    {
        setForm(form);
        parseParameters(params);
    };
    InteractionPotential(typename Functions::Form form, const std::vector<double> &params)
    {
        form_ = form;
        parameters_ = params;
    };
    virtual ~InteractionPotential() = default;
    InteractionPotential(const InteractionPotential &source) { *this = source; }
    InteractionPotential(InteractionPotential &&source) { *this = source; }
    InteractionPotential &operator=(const InteractionPotential &source)
    {
        form_ = source.form_;
        parameters_ = source.parameters_;
        return *this;
    }
    InteractionPotential &operator=(InteractionPotential &&source)
    {
        form_ = source.form_;
        parameters_ = source.parameters_;
        source.form_ = {};
        source.parameters_.clear();
        return *this;
    }

    /*
     * Parameter Data
     */
    protected:
    // Functional form of interaction
    std::optional<typename Functions::Form> form_;
    // InteractionPotential for interaction
    std::vector<double> parameters_;

    public:
    // Set functional form of interaction
    void setForm(typename Functions::Form form)
    {
        form_ = form;

        // Resize parameter vector if necessary
        if (!Functions::forms().validNArgs(*form_, parameters_.size(), true))
            parameters_.resize(Functions::forms().minArgs(*form_).value_or(0), 0.0);
    }
    // Return whether the interaction has been given a valid form
    bool hasValidForm() const { return form_.has_value(); }
    // Return functional form of interaction
    typename Functions::Form form() const { return *form_; }
    // Parse supplied vector of terms
    bool parseParameters(std::vector<std::string_view> terms)
    {
        // Do we have a suitable number of parameters
        if (!Functions::forms().validNArgs(form(), terms.size()))
            return false;

        // We allow either a set of plain values or a set of name=value assignments - we don't allow mixing of the two
        auto nAssigned =
            std::count_if(terms.begin(), terms.end(), [](const auto &s) { return s.find('=') != std::string::npos; });
        if (nAssigned == 0)
        {
            // Plain values
            parameters_.resize(terms.size(), 0.0);
            std::transform(terms.begin(), terms.end(), parameters_.begin(),
                           [](const auto &term) { return std::stod(std::string(term)); });
        }
        else if (nAssigned == terms.size())
        {
            // Name = value assignments
            // The parameters may not have been given in the expected order, so maintain/resize a value vector
            parameters_.clear();
            for (const auto &term : terms)
            {
                // Split the string into name and value parts
                auto name = DissolveSys::beforeChar(term, '=');
                if (name.empty())
                    return Messenger::error("Bad assignment found in parameters - no name present in '{}'.\n", term);
                auto value = DissolveSys::afterChar(term, '=');
                if (value.empty())
                    return Messenger::error("Bad assignment found in parameters - no value present in '{}'.\n", term);

                // Get the index of the named parameter
                auto index = Functions::parameterIndex(form(), name);
                if (!index)
                    return Messenger::error(
                        "Bad assignment found in parameters - '{}' is not a valid parameter for this interaction.\n", name);

                // Resize vector if necessary
                if (index.value() >= parameters_.size())
                    parameters_.resize(index.value() + 1, 0.0);
                parameters_[index.value()] = std::stod(std::string(value));
            }
        }
        else
            return Messenger::error(
                "Failed to parse parameters string - provide either plain values or name=value, but don't mix both.\n");

        return true;
    }
    // Parse parameters from specified string
    bool parseParameters(std::string_view paramString) { return parseParameters(DissolveSys::splitString(paramString)); }
    // Set form and parameters
    void setFormAndParameters(typename Functions::Form form, const std::vector<double> &params)
    {
        form_ = form;
        parameters_ = params;
    }
    bool setFormAndParameters(typename Functions::Form form, std::string_view paramString)
    {
        form_ = form;
        return parseParameters(paramString);
    }
    // Return number of parameters defined
    int nParameters() const { return parameters_.size(); }
    // Return array of parameters
    const std::vector<double> &parameters() const { return parameters_; }
    // Return parameters as name=value string
    std::string parametersAsString() const
    {
        auto id = 0;
        return joinStrings(parameters(), " ",
                           [&](const auto &value) { return std::format("{}={}", Functions::parameter(form(), id++), value); });
    }
};
#include <iostream>
// TOML Conversion
namespace Serialiser
{
template <class Functions> void put(const InteractionPotential<Functions> &potential, std::string tag, SerialisedValue &target)
{
    SerialisedValue result;
    Serialiser::put(potential.form(), "form", result);

    if (!potential.parameters().empty())
    {
        SerialisedValue potentialParameters;
        auto index = 0;
        for (auto &value : potential.parameters())
        {
            std::cout << std::format(" param = {}\n", Functions::parameter(potential.form(), index));
            potentialParameters[Functions::parameter(potential.form(), index++)] = value;
        }
        result["parameters"] = potentialParameters;
    }

    target[tag] = result;
    std::cout << result << std::endl;
}

} // namespace Serialiser
namespace Deserialiser
{
template <class Functions> void get(InteractionPotential<Functions> &potential, const SerialisedValueRef &source)
{
    typename Functions::Form form;
    Deserialiser::get(form, {source.node(), "form"});

    std::string parameters;
    if (source.node().contains("parameters"))
    {
        for (auto &[key, value] : source.node().at("parameters").as_table())
            parameters += key + "=" + std::to_string(value.as_floating()) + " ";
    }
    printf("PARAMS = %s\n", parameters.c_str());
    potential.setFormAndParameters(form, parameters);
}
} // namespace Deserialiser