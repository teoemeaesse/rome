#include "rm/plugin/plugin.hpp"

using namespace rome;
using namespace rome::core;

extern "C" RM_PLUGIN_API b8 rome_load_plugin(ECS&) { return true; }

extern "C" RM_PLUGIN_API void rome_unload_plugin(ECS&) { throw 42; }
