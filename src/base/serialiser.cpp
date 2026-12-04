// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "base/serialiser.h"

namespace Serialisable
{
void serialiseOnto(int a, std::string tag, SerialisedValue &target) { target[tag] = a; }
void serialiseOnto(double a, std::string tag, SerialisedValue &target) { target[tag] = a; }
void serialiseOnto(std::string_view a, std::string tag, SerialisedValue &target) { target[tag] = std::string(a); }
void serialiseOnto(std::string a, std::string tag, SerialisedValue &target) { target[tag] = a; }
} // namespace Serialisable

namespace Deserialisable
{
void deserialiseFrom(bool &a, const SerialisedValueRef &source)
{
    if (source.isValid())
        a = source.node().as_boolean();
}
void deserialiseFrom(int &a, const SerialisedValueRef &source)
{
    if (source.isValid())
        a = source.node().as_integer();
}
void deserialiseFrom(long &a, const SerialisedValueRef &source)
{
    if (source.isValid())
        a = source.node().as_integer();
}
void deserialiseFrom(float &a, const SerialisedValueRef &source)
{
    if (source.isValid())
        a = source.node().as_floating();
}
void deserialiseFrom(double &a, const SerialisedValueRef &source)
{
    if (source.isValid())
        a = source.node().as_floating();
}
void deserialiseFrom(std::string &a, const SerialisedValueRef &source)
{
    if (source.isValid())
        a = source.node().as_string();
}
} // namespace Deserialisable
