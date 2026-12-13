#include "rm/plugin/registry.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include <vector>

#if defined(RM_MACOS) || defined(RM_LINUX) || defined(RM_UNIX)
#include <dlfcn.h>
#endif

#include "rm/debug/log.hpp"

namespace rome::core {
    namespace Plugin {
#ifdef RM_MACOS
        static constexpr const char* LIBRARY_SUFFIX = ".dylib";
#else
        static constexpr const char* LIBRARY_SUFFIX = ".so";
#endif
        static constexpr const char* MANIFEST_FILE = "plugin.json";

        struct LoadingContext {
            std::string_view path;
            const LoadingContext* parent = nullptr;
        };

        static thread_local const LoadingContext* activeLoadingContext = nullptr;

        struct ScopedLoadingContext {
            explicit ScopedLoadingContext(const std::string_view path) : context{path, activeLoadingContext} { activeLoadingContext = &context; }

            ~ScopedLoadingContext() { activeLoadingContext = context.parent; }

            LoadingContext context;
        };

        static void* openLibrary(const std::string_view path) {
#if defined(RM_MACOS) || defined(RM_LINUX) || defined(RM_UNIX)
            return dlopen(std::string(path).c_str(), RTLD_NOW | RTLD_LOCAL);
#else
            return nullptr;
#endif
        }

        static void* findSymbol(void* handle, const char* name) {
            if (!handle) return nullptr;
#if defined(RM_MACOS) || defined(RM_LINUX) || defined(RM_UNIX)
            dlerror();
            return dlsym(handle, name);
#else
            return nullptr;
#endif
        }

        static const char* getLibraryError() {
#if defined(RM_MACOS) || defined(RM_LINUX) || defined(RM_UNIX)
            const char* error = dlerror();
            return error ? error : "unknown dynamic library error";
#else
            return "dynamic libraries are not implemented on this platform";
#endif
        }

        static std::string readPluginName(const std::filesystem::path& manifest) {
            const std::string path = manifest.string();

            std::ifstream stream(manifest);
            if (!stream) {
                RM_ERROR("Could not open plugin manifest '%s'", path.c_str());
                return "";
            }

            nlohmann::json json;
            try {
                json = nlohmann::json::parse(stream);
            } catch (const nlohmann::json::exception& e) {
                RM_ERROR("Invalid plugin manifest '%s': %s", path.c_str(), e.what());
                return "";
            }

            const auto name = json.find("name");
            if (name == json.end() || !name->is_string() || name->get_ref<const std::string&>().empty()) {
                RM_ERROR("Plugin manifest '%s' has no \"name\" string", path.c_str());
                return "";
            }

            const std::string& value = name->get_ref<const std::string&>();
            if (value.find_first_of("/\\") != std::string::npos || value.find("..") != std::string::npos) {
                RM_ERROR("Plugin manifest '%s' has an invalid name '%s'", path.c_str(), value.c_str());
                return "";
            }

            return value;
        }

        std::string Registry::resolvePath(const std::string_view path) const {
            namespace fs = std::filesystem;

            fs::path requested(path);
            if (!requested.is_absolute()) {
                if (activeLoadingContext) {
                    fs::path relativeToLoader = fs::path(activeLoadingContext->path).parent_path() / requested;
                    if (fs::exists(relativeToLoader)) requested = relativeToLoader;
                }
            }

            std::error_code error;
            fs::path resolved = fs::weakly_canonical(requested, error);
            if (error) resolved = fs::absolute(requested, error);
            if (error) return requested.string();
            return resolved.string();
        }

        b8 Registry::load(Descriptor&& descriptor, ECS& ecs) {
            const std::string resolvedPath = resolvePath(descriptor.path);
            if (resolvedPath.empty()) return false;

            {
                std::unique_lock lock(pluginsLock);
                for (const auto& entry : libraries) {
                    const Library& library = entry.second;
                    if (library.getLoadingPath() == resolvedPath) {
                        return true;
                    }
                }
            }

            for (const LoadingContext* context = activeLoadingContext; context; context = context->parent) {
                if (context->path == resolvedPath) {
                    RM_ERROR("Could not load plugin '%s': circular plugin dependency", resolvedPath.c_str());
                    return false;
                }
            }

            void* handle = openLibrary(resolvedPath);
            if (!handle) {
                RM_ERROR("Could not load plugin '%s': %s", resolvedPath.c_str(), getLibraryError());
                return false;
            }

            auto* loadSymbol = findSymbol(handle, LOAD_SYMBOL);
            if (!loadSymbol) {
                RM_ERROR("Plugin '%s' is missing '%s': %s", resolvedPath.c_str(), LOAD_SYMBOL, getLibraryError());
                Library{INVALID_ID, Descriptor{resolvedPath}, handle};
                return false;
            }

            auto load = reinterpret_cast<LoadFn>(loadSymbol);

            ScopedLoadingContext loadingContext(resolvedPath);
            load(ecs);

            std::unique_lock lock(pluginsLock);
            ID id = nextId++;
            descriptor.path = resolvedPath;
            libraries.try_emplace(id, id, std::move(descriptor), handle);
            return true;
        }

        b8 Registry::loadDirectory(const std::filesystem::path& directory, ECS& ecs) {
            namespace fs = std::filesystem;

            std::error_code error;
            if (!fs::is_directory(directory, error)) {
                RM_ERROR("Plugin directory '%s' does not exist", directory.string().c_str());
                return false;
            }

            std::vector<fs::path> manifests;
            for (const fs::directory_entry& entry : fs::directory_iterator(directory, error)) {
                const fs::path manifest = entry.path() / MANIFEST_FILE;
                if (entry.is_directory(error) && fs::is_regular_file(manifest, error)) manifests.push_back(manifest);
            }
            std::sort(manifests.begin(), manifests.end());

            b8 success = true;
            for (const fs::path& manifest : manifests) {
                const std::string name = readPluginName(manifest);
                if (name.empty()) {
                    success = false;
                    continue;
                }

                const std::string file = name + LIBRARY_SUFFIX;
                fs::path library = manifest.parent_path() / file;
                if (!fs::is_regular_file(library, error)) library = manifest.parent_path() / "bin" / file;
                if (!fs::is_regular_file(library, error)) {
                    RM_ERROR("Plugin '%s' has no library '%s' next to its manifest or in bin/", name.c_str(), file.c_str());
                    success = false;
                    continue;
                }

                if (!load(Descriptor{library.string()}, ecs)) success = false;
            }

            return success;
        }

        b8 Registry::unload(ID id, ECS& ecs) {
            decltype(libraries)::node_type library;
            {
                std::unique_lock lock(pluginsLock);
                auto it = libraries.find(id);
                if (it == libraries.end()) return false;

                library = libraries.extract(it);
            }

            library.mapped().unload(ecs);
            return true;
        }

        b8 Registry::unload(const std::string_view path, ECS& ecs) { return unload(get(path), ecs); }

        void Registry::unloadAll(ECS& ecs) {
            while (true) {
                ID id = INVALID_ID;
                {
                    std::shared_lock lock(pluginsLock);
                    if (libraries.empty()) return;
                    for (const auto& [libraryId, library] : libraries) {
                        if (libraryId > id) id = libraryId;
                    }
                }
                unload(id, ecs);
            }
        }

        b8 Registry::check(ID id) const noexcept {
            std::shared_lock lock(pluginsLock);
            return libraries.find(id) != libraries.end();
        }

        b8 Registry::check(const std::string_view path) const { return get(path) != INVALID_ID; }

        ID Registry::get(const std::string_view path) const {
            const std::string resolvedPath = resolvePath(path);
            std::shared_lock lock(pluginsLock);
            for (const auto& [id, library] : libraries) {
                if (library.getLoadingPath() == resolvedPath) return id;
            }
            return INVALID_ID;
        }

        u32 Registry::getSize() const noexcept {
            std::shared_lock lock(pluginsLock);
            return libraries.size();
        }
    }  // namespace Plugin
}  // namespace rome::core
