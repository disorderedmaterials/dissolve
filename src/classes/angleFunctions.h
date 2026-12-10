// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#pragma once

#include "base/enumOptions.h"

// Angle functional forms
class AngleFunctions
{
    public:
    enum class Form
    {
        None,
        Harmonic,
        Cosine,
        Cos2
    };
    // Return enum options for form
    static EnumOptions<Form> forms();
    // Return parameters for specified form
    static const std::vector<std::string> &parameters(Form form);
    // Return nth parameter for the given form
    static std::string parameter(Form form, int n);
    // Return index of parameter in the given form
    static std::optional<int> parameterIndex(Form form, std::string_view name);
};

EnumOptions<AngleFunctions::Form> getEnumOptions(AngleFunctions::Form);
