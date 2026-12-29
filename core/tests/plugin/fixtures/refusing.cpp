#include "rm/ecs/ecs.hpp"
#include "rm/plugin/plugin.hpp"

using namespace rome;
using namespace rome::core;

extern "C" RM_PLUGIN_API b8 rome_load_plugin(ECS&) { return false; }

extern "C" RM_PLUGIN_API void rome_unload_plugin(ECS& ecs) { ecs.revokeComponent("HostPluginState"); }
