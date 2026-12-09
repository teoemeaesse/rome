#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "rm/crypto/md5.hpp"

namespace fs = std::filesystem;

struct DigestEntry {
    char type;
    std::string relativePath;
    std::string contents;
};

static void append_record(std::string& payload, const DigestEntry& entry) {
    payload += entry.type;
    payload += ':';
    payload += std::to_string(entry.relativePath.size());
    payload += ':';
    payload += entry.relativePath;
    payload += ':';
    payload += std::to_string(entry.contents.size());
    payload += ':';
    payload += entry.contents;
    payload += '\n';
}

static std::string read_file(const fs::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Failed to read " + path.string());
    }

    return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

static void collect_tree(const fs::path& pluginRoot, const fs::path& root, std::vector<DigestEntry>& entries) {
    if (!fs::exists(root)) {
        throw std::runtime_error("Digest root does not exist: " + root.string());
    }

    entries.push_back({'d', fs::relative(root, pluginRoot).generic_string(), {}});

    fs::recursive_directory_iterator it(root);
    const fs::recursive_directory_iterator end;

    for (; it != end; ++it) {
        const fs::path path = it->path();
        const fs::file_status status = fs::symlink_status(path);

        if (fs::is_symlink(status)) {
            throw std::runtime_error("Digest does not support symlinks under include/ or src/: " + path.string());
        }

        DigestEntry entry{};
        entry.relativePath = fs::relative(path, pluginRoot).generic_string();

        if (fs::is_directory(status)) {
            entry.type = 'd';
        } else if (fs::is_regular_file(status)) {
            entry.type = 'f';
            entry.contents = read_file(path);
        } else {
            throw std::runtime_error("Digest only supports regular files and directories: " + path.string());
        }

        entries.push_back(std::move(entry));
    }
}

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: generate_digest <plugin-root>\n";
        return 1;
    }

    try {
        const fs::path pluginRoot = fs::weakly_canonical(argv[1]);
        std::vector<DigestEntry> entries;

        collect_tree(pluginRoot, pluginRoot / "include", entries);
        collect_tree(pluginRoot, pluginRoot / "src", entries);

        std::sort(entries.begin(), entries.end(), [](const DigestEntry& lhs, const DigestEntry& rhs) {
            if (lhs.relativePath == rhs.relativePath) {
                return lhs.type < rhs.type;
            }
            return lhs.relativePath < rhs.relativePath;
        });

        std::string payload;
        for (const DigestEntry& entry : entries) {
            append_record(payload, entry);
        }

        std::cout << static_cast<const std::string&>(rome::core::MD5(payload));
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << '\n';
        return 1;
    }

    return 0;
}
