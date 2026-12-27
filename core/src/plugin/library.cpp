#include "rm/plugin/library.hpp"

#include <dlfcn.h>

#include "rm/debug/log.hpp"

namespace rome::core {
    namespace Plugin {
        static const char* getLibraryError() {
            const char* error = dlerror();
            return error ? error : "unknown dynamic library error";
        }

        Library::Library(Manifest&& manifest, const std::string& path, void* handle)
            : manifest(std::move(manifest)), path(path), handle(handle) {}

        Library::~Library() { dlclose(handle); }

        std::unique_ptr<Library> Library::open(Manifest&& manifest, const std::filesystem::path& path) {
            void* handle = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
            if (!handle) {
                RM_ERROR("Could not open plugin '%s': %s", manifest.name.c_str(), getLibraryError());
                return nullptr;
            }
            return std::unique_ptr<Library>(new Library(std::move(manifest), path.string(), handle));
        }

        b8 Library::load(ECS& ecs) {
            auto load = reinterpret_cast<LoadFn>(findSymbol(LOAD_SYMBOL));
            if (!load) {
                RM_ERROR("Plugin '%s' is missing '%s': %s", manifest.name.c_str(), LOAD_SYMBOL, getLibraryError());
                return false;
            }

            b8 loaded = false;
            try {
                loaded = load(ecs);
            } catch (const std::exception& e) {
                RM_ERROR("Plugin '%s' threw while loading: %s", manifest.name.c_str(), e.what());
            } catch (...) {
                RM_ERROR("Plugin '%s' threw while loading", manifest.name.c_str());
            }
            if (!loaded) {
                RM_ERROR("Plugin '%s' failed to load", manifest.name.c_str());
                unload(ecs);
            }
            return loaded;
        }

        void Library::unload(ECS& ecs) {
            auto unload = reinterpret_cast<UnloadFn>(findSymbol(UNLOAD_SYMBOL));
            if (!unload) return;

            try {
                unload(ecs);
            } catch (const std::exception& e) {
                RM_ERROR("Plugin '%s' threw while unloading: %s", manifest.name.c_str(), e.what());
            } catch (...) {
                RM_ERROR("Plugin '%s' threw while unloading", manifest.name.c_str());
            }
        }

        void* Library::findSymbol(const char* name) const {
            dlerror();
            return dlsym(handle, name);
        }
    }  // namespace Plugin
}  // namespace rome::core
