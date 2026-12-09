// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#pragma once

#include "base/messenger.h"
#include "base/serialiser.h"
#include "classes/interactionPotential.h"
#include "classes/speciesAtom.h"
#include <string>
#include <vector>

// Forward Declarations
class SpeciesBaseNode;

// Base class for intramolecular interactions within Species
template <class Intra, class Functions> class SpeciesIntra
{
    public:
    explicit SpeciesIntra(SpeciesBaseNode *parent, typename Functions::Form form)
        : parent_(parent), interactionPotential_(form) {};
    virtual ~SpeciesIntra() = default;
    SpeciesIntra(const SpeciesIntra &source) : interactionPotential_(source.interactionPotential_.form()) { (*this) = source; }
    SpeciesIntra(SpeciesIntra &&source) = delete;
    SpeciesIntra &operator=(const SpeciesIntra &source)
    {
        parent_ = source.parent_;
        interactionPotential_ = source.interactionPotential_;
        commonTerm_ = source.commonTerm_;
        attached_[0] = source.attached_[0];
        attached_[1] = source.attached_[1];
        inCycle_ = source.inCycle_;

        return *this;
    }
    SpeciesIntra &operator=(SpeciesIntra &&source) = delete;

    /*
     * Parent Species
     */
    protected:
    // Parent species
    SpeciesBaseNode *parent_{nullptr};

    public:
    // Return parent species
    SpeciesBaseNode *parent() const { return parent_; }

    /*
     * SpeciesAtom Information
     */
    public:
    // Return vector of involved atoms
    virtual std::vector<const SpeciesAtom *> atoms() const = 0;

    /*
     * Interaction Parameters
     */
    protected:
    // Interaction potential describing interaction
    InteractionPotential<Functions> interactionPotential_;
    // Linked common term from which parameters should be taken (if relevant)
    const Intra *commonTerm_{nullptr};

    public:
    // Set functional form of interaction
    void setInteractionForm(typename Functions::Form form)
    {
        // Does this intramolecular interaction reference a set of common parameters?
        if (!commonTerm_)
            interactionPotential_.setForm(form);
        else
            Messenger::error("Refused to set intramolecular parameter since common parameters are referenced.\n");
    }
    // Return functional form of interaction
    typename Functions::Form interactionForm() const
    {
        return commonTerm_ ? commonTerm_->interactionForm() : interactionPotential_.form();
    }
    // Set interaction parameters
    bool setInteractionParameters(std::string params)
    {
        if (commonTerm_)
            return Messenger::error("Refused to set intramolecular parameters since common parameters are referenced.\n");

        std::vector<std::string_view> terms{DissolveSys::splitString(params)};
        return interactionPotential_.parseParameters(terms);
    }
    // Set form and parameters
    void setInteractionFormAndParameters(typename Functions::Form form, const std::vector<double> &params)
    {
        if (commonTerm_)
            Messenger::error("Refused to set intramolecular parameter since common parameters are referenced.\n");

        return interactionPotential_.setFormAndParameters(form, params);
    }
    bool setInteractionFormAndParameters(typename Functions::Form form, std::string params)
    {
        if (commonTerm_)
            return Messenger::error("Refused to set intramolecular parameter since common parameters are referenced.\n");

        return interactionPotential_.setFormAndParameters(form, params);
    }
    // Return array of parameters
    const std::vector<double> &interactionParameters() const
    {
        return commonTerm_ ? commonTerm_->interactionPotential_.parameters() : interactionPotential_.parameters();
    }
    // Return interaction potential
    const InteractionPotential<Functions> &interactionPotential() const { return interactionPotential_; }
    // Set linked common from which parameters should be taken
    void setCommonTerm(const Intra *common) { commonTerm_ = common; }
    // Return linked common term from which parameters should be taken
    const Intra *commonTerm() const { return commonTerm_; }
    // Detach from common term, if we are currently referencing one
    void detachFromCommonTerm()
    {
        if (!commonTerm_)
            return;

        // Copy common term parameters over our own
        interactionPotential_.setFormAndParameters(commonTerm_->interactionForm(), commonTerm_->interactionParameters());

        commonTerm_ = nullptr;
    }

    /*
     * Connections
     */
    private:
    // Number of SpeciesAtoms attached to termini (number of items stored in attached_ arrays)
    std::vector<int> attached_[2];
    // Whether the term is contained within a cycle
    bool inCycle_{false};

    public:
    // Set attached SpeciesAtoms for terminus specified
    void setAttachedAtoms(int terminus, const std::vector<int> &atoms) { attached_[terminus] = atoms; }
    // Set attached SpeciesAtoms for terminus specified (single index)
    void setAttachedAtoms(int terminus, int index)
    {
        attached_[terminus].clear();
        attached_[terminus].push_back(index);
    }
    // Return vector of attached indices for terminus specified
    const std::vector<int> &attachedAtoms(int terminus) const { return attached_[terminus]; }
    // Set whether the term is contained within a cycle
    void setInCycle(bool b) { inCycle_ = b; }
    // Return whether the term is contained within a cycle
    bool inCycle() const { return inCycle_; }

    /*
     * Identifying Name
     */
    public:
    // Set identifying name (if a common term)
    virtual void setName(std::string_view name) { throw(std::runtime_error("Can't set the name of a base SpeciesIntra.\n")); }
    // Return identifying name (if a common term)
    virtual std::string_view name() const { return ""; }

    /*
     * Serialisation
     */
    public:
    // Express as a serialisable value
    void serialise(std::string tag, SerialisedValue &target) const
    {
        auto &result = target[tag];

        if (commonTerm_)
            result["common"] = std::format("{}", commonTerm_->name());
        else
        {
            result["form"] = Functions::forms().keyword(interactionForm());

            auto values = interactionPotential().parameters();
            if (!values.empty())
            {
                SerialisedValue parametersNode;
                std::vector<std::string> parameters = Functions::parameters(interactionForm());
                if (parameters.empty())
                    parametersNode = values;
                else
                    for (auto parameterIndex = 0; parameterIndex < values.size(); ++parameterIndex)
                        parametersNode[parameters[parameterIndex]] = values[parameterIndex];
                result["parameters"] = parametersNode;
            }
        }
    }
    // Read values from a serialisable value
    template <typename Lambda> void deserialise(const SerialisedValue &source, Lambda lambda)
    {
        // Common tag - used by individual species terms (not the common terms themselves) to specify a reference to a common
        // term. If it doesn't exist, serialise form and parameters as normal.
        if (source.contains("common"))
        {
            std::string cmmn = source.at("common").as_string();
            auto common = lambda(cmmn);
            if (!common)
                throw std::runtime_error("Common Term not found.");
            setCommonTerm(&common->get());
        }
        else
            SpeciesIntra::deserialise(source);
    }
    // Read values from a serialisable value
    void deserialise(const SerialisedValue &source)
    {
        if (source.contains("form"))
        {
            std::string form = source.at("form").as_string();
            setInteractionForm(Functions::forms().enumeration(form));
        }
        if (source.contains("parameters"))
        {
            auto params = source.at("parameters");
            auto names = Functions::parameters(interactionForm());
            std::vector<double> values;
            std::map<std::string, double> map;
            switch (params.type())
            {
                case toml::value_t::array:
                    values = toml::get<std::vector<double>>(params);
                    break;
                case toml::value_t::table:
                    map = toml::get<std::map<std::string, double>>(params);
                    std::transform(names.begin(), names.end(), std::back_inserter(values),
                                   [&map](const auto &name) { return map[name]; });
                    break;
                default:
                    throw toml::type_error("Cannot understand parameter value", params.location());
            }
            setInteractionFormAndParameters(interactionForm(), values);
        }
    }
};
