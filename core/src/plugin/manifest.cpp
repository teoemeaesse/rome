#include "rm/plugin/manifest.hpp"

#include "rm/debug/log.hpp"
#include "rm/serial/json.hpp"

namespace rome::core {
    namespace Plugin {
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
