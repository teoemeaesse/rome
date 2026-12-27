#pragma once

#include <string>
#include <string_view>

#include "rm/plugin/manifest.hpp"

namespace rome::core {
    namespace Plugin {
        /**
         * @brief A plugin descriptor defines the plugin to load.
         */
        struct Descriptor {
            std::string name;               ///< The plugin name.
            Version min = Version::Zero();  ///< The lowest accepted version.
            Version max = Version::Max();   ///< The highest accepted version.
        };

        /**
         * @brief Builds a plugin descriptor given its name. Accepts the installed version unless constrained.
         */
        class Builder {
            public:
            Builder(const std::string_view name);
            ~Builder() = default;
            Builder(const Builder&) = delete;
            Builder& operator=(const Builder&) = delete;
            Builder(Builder&&) = delete;
            Builder& operator=(Builder&&) = delete;

            /**
             * @brief Sets the lowest accepted version.
             * @param version The lowest accepted version, written as major.minor.patch.
             * @return This builder.
             * @throws Exception::Type::InvalidArgument if the text is not a version.
             */
            Builder& setMinVersion(const std::string_view version);

            /**
             * @brief Sets the highest accepted version.
             * @param version The highest accepted version, written as major.minor.patch.
             * @return This builder.
             * @throws Exception::Type::InvalidArgument if the text is not a version.
             */
            Builder& setMaxVersion(const std::string_view version);

            /**
             * @brief Creates a ready-to-submit plugin descriptor.
             * @return A fully-populated descriptor.
             * @throws Exception::Type::InvalidArgument if the lowest accepted version is above the highest.
             */
            Descriptor&& build();

            private:
            Descriptor descriptor;  ///< The plugin descriptor being built.
        };
    }  // namespace Plugin
}  // namespace rome::core
