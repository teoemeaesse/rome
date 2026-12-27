#include "rm/plugin/descriptor.hpp"

#include <format>
#include <utility>

#include "rm/debug/exception.hpp"

namespace rome::core {
    namespace Plugin {
        Builder::Builder(const std::string_view name) : descriptor{std::string(name)} {}

        Builder& Builder::setMinVersion(const std::string_view version) {
            const std::optional<Version> parsed = Version::fromString(version);
            if (!parsed) {
                const std::string message =
                    std::format("Invalid version '{}' for plugin '{}'", version, descriptor.name);
                THROW_CORE_EXCEPTION(Exception::Type::InvalidArgument, message.c_str());
            }
            descriptor.min = *parsed;
            return *this;
        }

        Builder& Builder::setMaxVersion(const std::string_view version) {
            const std::optional<Version> parsed = Version::fromString(version);
            if (!parsed) {
                const std::string message =
                    std::format("Invalid version '{}' for plugin '{}'", version, descriptor.name);
                THROW_CORE_EXCEPTION(Exception::Type::InvalidArgument, message.c_str());
            }
            descriptor.max = *parsed;
            return *this;
        }

        Descriptor&& Builder::build() {
            if (descriptor.min > descriptor.max) {
                const std::string message =
                    std::format("Plugin '{}' requests {} to {}, which no version satisfies", descriptor.name,
                                descriptor.min.toString(), descriptor.max.toString());
                THROW_CORE_EXCEPTION(Exception::Type::InvalidArgument, message.c_str());
            }
            return std::move(descriptor);
        }
    }  // namespace Plugin
}  // namespace rome::core
