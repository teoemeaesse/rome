#pragma once

#include <filesystem>
#include <memory>

#include "rm/plugin/manifest.hpp"
#include "rm/plugin/plugin.hpp"

namespace rome::core {
    namespace Plugin {
        /**
         * @brief Owns one dynamically loaded plugin library.
         */
        class Library final {
            public:
            ~Library();
            Library(const Library& other) = delete;
            Library(Library&& other) = delete;
            Library& operator=(const Library& other) = delete;
            Library& operator=(Library&& other) = delete;

            /**
             * @brief Attempts to open a plugin dynamic library.
             * @param manifest The plugin manifest.
             * @param path The plugin library path.
             * @return The open library, or null if it could not be opened.
             */
            static std::unique_ptr<Library> open(Manifest&& manifest, const std::filesystem::path& path);

            /**
             * @brief Runs the plugin load hook, unwinding if it fails or throws.
             * @param ecs The ECS instance.
             * @return True if the plugin exports a load hook and it succeeded, false otherwise.
             */
            b8 load(ECS& ecs);

            /**
             * @brief Runs the plugin unload hook if one was exported.
             * @param ecs The ECS instance.
             */
            void unload(ECS& ecs);

            inline const Manifest& getManifest() const noexcept { return manifest; }
            inline std::string_view getPath() const noexcept { return path; }

            private:
            Library(Manifest&& manifest, const std::string& path, void* handle);

            void* findSymbol(const char* name) const;

            Manifest manifest;  ///< The plugin manifest.
            std::string path;   ///< The resident path.
            void* handle;       ///< The native dynamic library handle.
        };
    }  // namespace Plugin
}  // namespace rome::core
