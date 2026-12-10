// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "base/serialiser.h"

namespace Serialiser
{
// PODs
void put(int a, std::string tag, SerialisedValue &target) { target[tag] = a; }
void put(long int a, std::string tag, SerialisedValue &target) { target[tag] = a; }
void put(double a, std::string tag, SerialisedValue &target) { target[tag] = a; }
void put(bool a, std::string tag, SerialisedValue &target) { target[tag] = a; }
void put(std::string_view a, std::string tag, SerialisedValue &target) { target[tag] = std::string(a); }
void put(std::string a, std::string tag, SerialisedValue &target) { target[tag] = a; }
} // namespace Serialiser

namespace Deserialiser
{
void get(bool &a, const SerialisedValueRef &source) { a = source.node().as_boolean(); }
void get(int &a, const SerialisedValueRef &source) { a = source.node().as_integer(); }
void get(long &a, const SerialisedValueRef &source) { a = source.node().as_integer(); }
void get(float &a, const SerialisedValueRef &source) { a = source.node().as_floating(); }
void get(double &a, const SerialisedValueRef &source) { a = source.node().as_floating(); }
void get(std::string &a, const SerialisedValueRef &source) { a = source.node().as_string(); }
void get(std::filesystem::path &a, const SerialisedValueRef &source) { a = source.node().as_string(); }
} // namespace Deserialiser
