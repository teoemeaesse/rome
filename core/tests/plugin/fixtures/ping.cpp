#include "rm/ecs/ecs.hpp"
#include "rm/plugin/plugin.hpp"

using namespace rome;
using namespace rome::core;

extern "C" RM_PLUGIN_API b8 rome_load_plugin(ECS& ecs) { return ecs.loadPlugin(ecs.createPlugin("pong").build()); }
