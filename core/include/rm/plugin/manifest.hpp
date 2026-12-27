#pragma once

#include <compare>
#include <optional>
#include <string>
#include <string_view>

#include "nlohmann/json_fwd.hpp"
#include "rm/prelude.hpp"
#include "rm/reflection/external/primitives.hpp"
#include "rm/reflection/external/string.hpp"
#include "rm/reflection/external/uuid.hpp"
#include "rm/reflection/traits/field.hpp"

namespace rome::core {
    namespace Plugin {
        /**
         * @brief A semantic plugin version.
         */
        class Version final {
            public:
            auto operator<=>(const Version&) const = default;

            /**
             * @brief Writes the version as major.minor.patch.
             * @return The version text.
             */
            [[nodiscard]] std::string toString() const;

            /**
             * @brief Gets version zero (0.0.0).
             * @return Version zero.
             */
            [[nodiscard]] static Version Zero() noexcept;

            /**
             * @brief Gets the highest possible version.
             * @return The highest version.
             */
            [[nodiscard]] static Version Max() noexcept;

            /**
             * @brief Parses a version written as major.minor.patch.
             * @param text The version text.
             * @return The version, or nullopt if the version text is invalid.
             */
            [[nodiscard]] static std::optional<Version> fromString(const std::string_view text) noexcept;

            private:
            RM_REFLECT;

            u32 major;
            u32 minor;
            u32 patch;

            Version(const u32 major, const u32 minor, const u32 patch) noexcept;
        };

        /**
         * @brief The properties declared in a plugin.json.
         */
        struct Manifest {
            std::string name;                   ///< The plugin name. Also names its library file.
            UUID uuid = UUID::Nil();            ///< The plugin UUID.
            Version version = Version::Zero();  ///< The plugin version.
            std::string author;                 ///< The plugin author.
            std::string date;                   ///< The plugin creation date.
            std::string description;            ///< A short plugin description.
            std::string digest;                 ///< The digest of the plugin sources.

            RM_REFLECT;

            /**
             * @brief Populates a manifest from a json format.
             * @param json The json to load.
             * @return A valid manifest or nullopt if the json is invalid.
             */
            static std::optional<Manifest> fromJson(const nlohmann::json& json);
        };
    }  // namespace Plugin
}  // namespace rome::core

RM_REFLECT_IMPL(rome::core::Plugin::Version, "rome::core::Plugin::Version",
                Fields().with<&Self::major>("major").with<&Self::minor>("minor").with<&Self::patch>("patch"));

RM_REFLECT_IMPL(rome::core::Plugin::Manifest, "rome::core::Plugin::Manifest",
                Fields()
                    .with<&Self::name>("name")
                    .with<&Self::uuid>("uuid")
                    .with<&Self::version>("version")
                    .with<&Self::author>("author")
                    .with<&Self::date>("date")
                    .with<&Self::description>("description")
                    .with<&Self::digest>("digest"));
