#include <exception>

#include "rm/ecs/ecs.hpp"
#include "rm/plugin/plugin.hpp"

using namespace rome;
using namespace rome::core;

struct PluginError : std::exception {
    const char* what() const noexcept override { return "thrown by the load hook"; }
};

extern "C" RM_PLUGIN_API b8 rome_load_plugin(ECS&) { throw PluginError(); }

extern "C" RM_PLUGIN_API void rome_unload_plugin(ECS& ecs) { ecs.revokeComponent("HostPluginState"); }
