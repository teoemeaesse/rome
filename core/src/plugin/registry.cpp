#include "rm/plugin/registry.hpp"

#include <algorithm>
#include <fstream>
#include <nlohmann/json.hpp>
#include <vector>

#include "rm/debug/log.hpp"

namespace rome::core {
    namespace Plugin {
#ifdef RM_MACOS
        static constexpr const char* LIBRARY_SUFFIX = ".dylib";
#else
        static constexpr const char* LIBRARY_SUFFIX = ".so";
#endif
        static constexpr const char* MANIFEST_FILE = "plugin.json";

        static std::optional<Manifest> readPluginManifest(const std::filesystem::path& path) {
            std::ifstream stream(path);
            if (!stream) {
                RM_ERROR("Could not open plugin manifest '%s'", path.c_str());
                return std::nullopt;
            }

            nlohmann::json json;
            try {
                json = nlohmann::json::parse(stream);
            } catch (const nlohmann::json::exception& e) {
                RM_ERROR("Invalid plugin manifest '%s': %s", path.c_str(), e.what());
                return std::nullopt;
            }

            std::optional<Manifest> manifest = Manifest::fromJson(json);
            if (!manifest) RM_ERROR("Invalid plugin manifest '%s'", path.c_str());
            return manifest;
        }

        static b8 accepts(const Descriptor& descriptor, const Version& version) {
            if (descriptor.min <= version && version <= descriptor.max) return true;

            std::string range = descriptor.min.toString();
            if (descriptor.max == Version::Max()) {
                range += " or newer";
            } else if (descriptor.min == Version::Zero()) {
                range = descriptor.max.toString() + " or older";
            } else if (descriptor.min != descriptor.max) {
                range += " to " + descriptor.max.toString();
            }

            RM_ERROR("Plugin '%s' is %s, but %s was requested", descriptor.name.c_str(), version.toString().c_str(), range.c_str());
            return false;
        }

        Registry::Registry(const std::filesystem::path& pluginDirectory) : pluginDirectory(pluginDirectory) {}

        b8 Registry::load(Descriptor&& descriptor, ECS& ecs) {
            namespace fs = std::filesystem;

            for (const auto& [id, library] : libraries) {
                const Manifest& loaded = library->getManifest();
                if (loaded.name == descriptor.name) return accepts(descriptor, loaded.version);
            }
            if (loading.contains(descriptor.name)) {
                RM_ERROR("Could not load plugin '%s': circular plugin dependency", descriptor.name.c_str());
                return false;
            }
            if (pluginDirectory.empty()) {
                RM_ERROR("Could not load plugin '%s': no plugin directory", descriptor.name.c_str());
                return false;
            }

            const fs::path folder = pluginDirectory / descriptor.name;
            std::optional<Manifest> manifest = readPluginManifest(folder / MANIFEST_FILE);
            if (!manifest) return false;
            if (manifest->name != descriptor.name) {
                RM_ERROR("Could not load plugin '%s': its manifest is named '%s'", descriptor.name.c_str(), manifest->name.c_str());
                return false;
            }
            if (!accepts(descriptor, manifest->version)) return false;

            const std::string file = descriptor.name + LIBRARY_SUFFIX;
            std::error_code error;
            fs::path path = folder / file;
            if (!fs::is_regular_file(path, error)) path = folder / "bin" / file;
            if (!fs::is_regular_file(path, error)) {
                RM_ERROR("Plugin '%s' has no library '%s' next to its manifest or in bin/", descriptor.name.c_str(), file.c_str());
                return false;
            }

            std::unique_ptr<Library> library = Library::open(std::move(*manifest), path);
            if (!library) return false;

            loading.insert(descriptor.name);
            const b8 loaded = library->load(ecs);
            loading.erase(descriptor.name);
            if (!loaded) return false;

            libraries.try_emplace(nextId++, std::move(library));
            return true;
        }

        b8 Registry::loadAll(ECS& ecs) {
            namespace fs = std::filesystem;

            std::error_code error;
            if (!fs::is_directory(pluginDirectory, error)) {
                RM_ERROR("Plugin directory '%s' does not exist", pluginDirectory.string().c_str());
                return false;
            }

            std::vector<std::string> names;
            for (const fs::directory_entry& entry : fs::directory_iterator(pluginDirectory, error)) {
                if (entry.is_directory(error) && fs::is_regular_file(entry.path() / MANIFEST_FILE, error))
                    names.push_back(entry.path().filename().string());
            }
            std::sort(names.begin(), names.end());

            b8 success = true;
            for (const std::string& name : names) {
                if (!load(Builder(name).build(), ecs)) success = false;
            }

            return success;
        }

        b8 Registry::unload(ID id, ECS& ecs) {
            auto it = libraries.find(id);
            if (it == libraries.end()) return false;

            std::unique_ptr<Library> library = std::move(it->second);
            libraries.erase(it);
            library->unload(ecs);
            return true;
        }

        b8 Registry::unload(const std::string_view name, ECS& ecs) { return unload(get(name), ecs); }

        void Registry::unloadAll(ECS& ecs) {
            while (!libraries.empty()) unload(libraries.rbegin()->first, ecs);
        }

        b8 Registry::check(ID id) const noexcept {
            return libraries.find(id) != libraries.end();
        }

        b8 Registry::check(const std::string_view name) const { return get(name) != INVALID_ID; }

        ID Registry::get(const std::string_view name) const {
            for (const auto& [id, library] : libraries) {
                if (library->getManifest().name == name) return id;
            }
            return INVALID_ID;
        }

        u32 Registry::getSize() const noexcept {
            return libraries.size();
        }
    }  // namespace Plugin
}  // namespace rome::core
