#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <unordered_set>

#include "rm/plugin/descriptor.hpp"
#include "rm/plugin/library.hpp"
#include "rm/plugin/plugin.hpp"

namespace rome::core {
    namespace Plugin {
        /**
         * @brief Owns dynamically loaded plugins.
         * @note Not thread-safe. TODO: Load in registry via single-threaded queue
         */
        class Registry final {
            public:
            /**
             * @brief Creates an empty plugin registry.
             * @param pluginDirectory Holds one folder per plugin, named after it and holding its plugin.json.
             */
            explicit Registry(const std::filesystem::path& pluginDirectory);
            ~Registry() = default;
            Registry(const Registry&) = delete;
            Registry& operator=(const Registry&) = delete;
            Registry(Registry&&) = delete;
            Registry& operator=(Registry&&) = delete;

            /**
             * @brief Loads the plugin matching a descriptor and runs its load entry point.
             * @param descriptor The plugin descriptor.
             * @param ecs The ECS instance exposed to the plugin.
             * @return True if the plugin loaded or was already loaded, false otherwise.
             * @note The loader resolves to a folder named after the plugin in the pluginDirectory.
             */
            b8 load(Descriptor&& descriptor, ECS& ecs);

            /**
             * @brief Loads every plugin in the plugin directory.
             * @param ecs The ECS instance to register the plugins.
             * @return True if every plugin loaded successfully, false otherwise.
             */
            b8 loadAll(ECS& ecs);

            /**
             * @brief Unloads a plugin and runs its unload hook.
             * @param id The plugin ID.
             * @param ecs The ECS instance exposed to the plugin.
             * @return True if the plugin exists in the registry, false otherwise.
             */
            b8 unload(ID id, ECS& ecs);

            /**
             * @brief Unloads a plugin by name and runs its unload hook.
             * @param name The plugin name.
             * @param ecs The ECS instance exposed to the plugin.
             * @return True if the plugin exists in the registry, false otherwise.
             */
            b8 unload(const std::string_view name, ECS& ecs);

            /**
             * @brief Checks whether a plugin declaration with the given ID exists.
             * @param id The plugin ID.
             * @return True if the plugin exists in the registry, false otherwise.
             */
            b8 check(ID id) const noexcept;

            /**
             * @brief Checks whether a plugin declaration with the given name exists.
             * @param name The plugin name.
             * @return True if the plugin exists in the registry, false otherwise.
             */
            b8 check(const std::string_view name) const;

            /**
             * @brief Unloads every loaded plugin, most recently loaded first.
             * @param ecs The ECS instance exposed to each plugin.
             */
            void unloadAll(ECS& ecs);

            /**
             * @brief Gets a loaded plugin ID by name.
             * @param name The plugin name.
             * @return The plugin ID, or Plugin::INVALID_ID if not found.
             */
            ID get(const std::string_view name) const;

            /**
             * @brief Gets the number of plugins in the registry.
             * @return The number of plugins.
             */
            u32 getSize() const noexcept;

            private:
            const std::filesystem::path pluginDirectory;       ///< Holds one folder per plugin.
            std::map<ID, std::unique_ptr<Library>> libraries;  ///< Maps plugin IDs to loaded libraries, in load order.
            std::unordered_set<std::string> loading;           ///< Names of the plugins being loaded.
            ID nextId = 1;                                     ///< Next plugin ID to assign.
        };
    }  // namespace Plugin
}  // namespace rome::core
