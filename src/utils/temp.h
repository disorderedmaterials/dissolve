// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#pragma once

#include <algorithm>
#include <filesystem>
#include <format>
#include <fstream>
#include <optional>
#include <stdexcept>

namespace Utils
{
class TempDir
{
    public:
    // Create a temp object.
    //
    // This creates a temporary directory at a given path
    TempDir(const std::filesystem::path &root, std::string dir, bool persist = false) : tempPath_(root / dir), persist_(persist)
    {
        if (dir.empty())
        {
            throw std::runtime_error(
                std::format("Attempted to create a directory at {} but no subdirectory name was provided", root.string())
                    .c_str());
            return;
        }

        ownsContent_ = true;
        if (!std::filesystem::create_directory(tempPath_))
            throw std::runtime_error(
                std::format("Attempted to create a directory at {} but the operation failed.", tempPath_.string()).c_str());
    }
    // Create a temp object.
    //
    // At minimum this creates a temp path. If a dir name is provided,
    // then a new subdirectory will be created with that name at the location of temp path, and
    // the objects own path method will return this.
    TempDir(std::optional<std::string> dir = {}, bool autoRename = false, bool persist = false)
        : persist_(persist), tempPath_(std::filesystem::temp_directory_path())
    {
        if (!dir)
            return;

        auto dirPath = tempPath_ / *dir;
        if (std::filesystem::exists(dirPath))
            if (!autoRename)
                throw std::runtime_error(
                    std::format("Attempted to create a directory at {} but one with the same name already exists",
                                dirPath.string())
                        .c_str());
            else
                dirPath = std::filesystem::path(dirPath.string() + " (2)");

        auto created = std::filesystem::create_directory(dirPath);
        if (!created)
            throw std::runtime_error(
                std::format("Attempted to create a directory at {} but the operation failed.", dirPath.string()).c_str());

        tempPath_ = dirPath;
        ownsContent_ = true;
    }
    virtual ~TempDir()
    {
        if (canAutoRemove())
            std::filesystem::remove_all(tempPath_);
    }

    // Returns bool - true if this path is valid
    bool exists() const { return std::filesystem::exists(this->operator std::filesystem::path()); }

    // Returns bool - true if this path contains a valid child path (such as a subdirectory)
    bool childExists(std::string name) const { return std::filesystem::exists(this->operator std::filesystem::path() / name); }

    // Get the file name on conversion to string
    virtual operator std::string() const { return tempPath_.generic_string(); }
    virtual operator std::filesystem::path() const { return tempPath_.c_str(); }

    protected:
    // A switch to control deleting the temp files (if marked as non-persisting, delete contents on destruction)
    bool persist_;

    private:
    // Path of the temp file
    std::filesystem::path tempPath_;
    // Bool - true if this temp path owns content, for instance if a new directory was created at this path
    bool ownsContent_{false};

    private:
    // Returns bool - true if we can automatically remove any contents of the path (for instance, if the path is to an existing
    // directory such as AppData/Temp, then we cannot remove the content)
    bool canAutoRemove() const { return !persist_ && ownsContent_; };
};

class TempFile : public TempDir
{
    public:
    // Create a temp file.
    //
    // If the name is not given, then a random name will be chosen.
    // Adding a second parameter of `False` will cause the file to
    // persist, which may be useful while debugging.
    TempFile(std::optional<std::string> name = {}, bool deleteFile = true) : TempDir({}, !deleteFile)
    {
        filePath_ = TempDir::operator std::filesystem::path();
        filePath_ /= name ? *name : randomName() + ".dissolve.tmp";
    }
    ~TempFile() override
    {
        if (out_.is_open())
            out_.close();
        if (persist_)
            return;

        std::filesystem::remove(filePath_);
    }

    std::ofstream &out()
    {
        if (!out_.is_open())
            out_.open(filePath_);

        return out_;
    }

    // Get the file name on conversion to string
    operator std::string() const override { return filePath_.generic_string(); }
    operator std::filesystem::path() const override { return filePath_.c_str(); }

    private:
    // The actual path of the temp file
    std::filesystem::path filePath_;
    // A local stream that can be used for writing
    std::ofstream out_;
    // Generate random names for files
    static std::string randomName()
    {
        std::string result(10, ' ');
        std::ranges::generate(
            result, [] { return std::string_view("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz").at(rand() % 52); });
        return result;
    }
};
}; // namespace Utils
