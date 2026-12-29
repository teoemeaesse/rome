#include "rm/ecs/ecs.hpp"
#include "rm/plugin/plugin.hpp"
#include "rm/reflection/external/primitives.hpp"
#include "rm/reflection/traits/field.hpp"

using namespace rome;
using namespace rome::core;

struct DependentPluginState {
    i32 value = 0;

    RM_REFLECT;
};
RM_REFLECT_IMPL(DependentPluginState, "DependentPluginState", Fields().with<&DependentPluginState::value>("value"));

static Plugin::ID dependencyPluginId = Plugin::INVALID_ID;
static System::ID dependentSystemId = System::INVALID_ID;

extern "C" RM_PLUGIN_API b8 rome_load_plugin(ECS& ecs) {
    if (!ecs.loadPlugin(ecs.createPlugin("dependency").build())) return false;
    dependencyPluginId = ecs.getPluginID("dependency");
    ecs.submitComponent<DependentPluginState>();
    ecs.submitSystem(ecs.createSystem("test.plugin.dependent")
                         .writes<DependentPluginState>()
                         .requireFull()
                         .build([](System::Context&) {}));
    dependentSystemId = ecs.getSystemID("test.plugin.dependent");
    return true;
}

extern "C" RM_PLUGIN_API void rome_unload_plugin(ECS& ecs) {
    if (ecs.revokeSystem(dependentSystemId)) dependentSystemId = System::INVALID_ID;
    ecs.revokeComponent<DependentPluginState>();

    if (ecs.checkPlugin("dependency")) ecs.revokeComponent("HostPluginState");
    if (ecs.unloadPlugin(dependencyPluginId)) dependencyPluginId = Plugin::INVALID_ID;
}
