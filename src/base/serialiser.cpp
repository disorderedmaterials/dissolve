// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "base/serialiser.h"

namespace Serialiser
{
// PODs
void put(const int &a, std::string tag, SerialisedValue &destination) { destination[tag] = a; }
void put(const long int &a, std::string tag, SerialisedValue &destination) { destination[tag] = a; }
void put(const double &a, std::string tag, SerialisedValue &destination) { destination[tag] = a; }
void put(const bool &a, std::string tag, SerialisedValue &destination) { destination[tag] = a; }
void put(const std::string_view &a, std::string tag, SerialisedValue &destination) { destination[tag] = std::string(a); }
void put(const std::string &a, std::string tag, SerialisedValue &destination) { destination[tag] = a; }
void put(const std::filesystem::path &a, std::string tag, SerialisedValue &destination) { destination[tag] = a; };

// PODs and stdlib classes requiring conversion
void get(bool &a, const SerialisedValueRef &origin) { a = origin.node().as_boolean(); }
void get(int &a, const SerialisedValueRef &origin) { a = origin.node().as_integer(); }
void get(long &a, const SerialisedValueRef &origin) { a = origin.node().as_integer(); }
void get(float &a, const SerialisedValueRef &origin) { a = origin.node().as_floating(); }
void get(double &a, const SerialisedValueRef &origin) { a = origin.node().as_floating(); }
void get(std::string &a, const SerialisedValueRef &origin) { a = origin.node().as_string(); }
void get(std::filesystem::path &a, const SerialisedValueRef &origin) { a = origin.node().as_string(); }
} // namespace Serialiser
