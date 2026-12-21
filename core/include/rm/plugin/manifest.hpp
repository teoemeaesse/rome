#pragma once

#include <compare>
#include <optional>
#include <string>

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
        struct Version {
            u32 major = 0;
            u32 minor = 0;
            u32 patch = 0;

            auto operator<=>(const Version&) const = default;

            RM_REFLECT;
        };

        /**
         * @brief The properties declared in a plugin.json.
         */
        struct Manifest {
            std::string name;         ///< The plugin name. Also names its library file.
            UUID uuid = UUID::Nil();  ///< The plugin UUID.
            Version version;          ///< The plugin version.
            std::string author;       ///< The plugin author.
            std::string date;         ///< The plugin creation date.
            std::string description;  ///< A short plugin description.
            std::string digest;       ///< The digest of the plugin sources.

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
