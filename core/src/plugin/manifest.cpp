#include "rm/plugin/manifest.hpp"

#include <charconv>
#include <limits>

#include "rm/debug/log.hpp"
#include "rm/serial/json.hpp"

namespace rome::core {
    namespace Plugin {
        Version::Version(const u32 major, const u32 minor, const u32 patch) noexcept
            : major(major), minor(minor), patch(patch) {}

        Version Version::Zero() noexcept { return Version(0, 0, 0); }

        Version Version::Max() noexcept {
            constexpr u32 MAX = std::numeric_limits<u32>::max();
            return Version(MAX, MAX, MAX);
        }

        std::optional<Version> Version::fromString(const std::string_view text) noexcept {
            u32 parts[3];
            const char* next = text.data();
            const char* const end = next + text.size();
            for (u32 i = 0; i < 3; i++) {
                if (i > 0 && (next == end || *next++ != '.')) return std::nullopt;
                const auto [parsed, error] = std::from_chars(next, end, parts[i]);
                if (error != std::errc()) return std::nullopt;
                next = parsed;
            }
            if (next != end) return std::nullopt;
            return Version(parts[0], parts[1], parts[2]);
        }

        std::string Version::toString() const {
            return std::to_string(major) + "." + std::to_string(minor) + "." + std::to_string(patch);
        }

        std::optional<Manifest> Manifest::fromJson(const nlohmann::json& json) {
            Serial::JsonReader reader(json);
            Manifest manifest;
            if (!Serial::read(reader, manifest)) return std::nullopt;

            const std::string& name = manifest.name;
            if (name.empty() || name == "." || name == ".." || name.find_first_of("/\\") != std::string::npos) {
                RM_ERROR("Invalid plugin name '%s'", name.c_str());
                return std::nullopt;
            }

            return manifest;
        }
    }  // namespace Plugin
}  // namespace rome::core
