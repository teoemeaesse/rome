#include "rm/plugin/plugin.hpp"

#include <gtest/gtest.h>

#include "rm/ecs/ecs.hpp"
#include "rm/reflection/external/primitives.hpp"
#include "rm/reflection/traits/field.hpp"

using namespace rome;
using namespace rome::core;

namespace {
    struct HostPluginState {
        i32 value = 0;

        RM_REFLECT;
    };

    class PluginTest : public ::testing::Test {
        protected:
        ECS ecs{RM_TEST_PLUGIN_DIR "/basic"};
    };
}  // namespace
RM_REFLECT_IMPL(HostPluginState, "HostPluginState", Fields().with<&Self::value>("value"));

TEST_F(PluginTest, Load_ValidPlugin_LoadsSystem) {
    EXPECT_TRUE(ecs.loadPlugin(ecs.createPlugin("standalone").build()));
    const Plugin::ID plugin = ecs.getPluginID("standalone");

    EXPECT_NE(plugin, Plugin::INVALID_ID);
    EXPECT_TRUE(ecs.checkPlugin(plugin));
    EXPECT_TRUE(ecs.checkPlugin("standalone"));
    EXPECT_EQ(ecs.getPluginCount(), 1);
    EXPECT_TRUE(ecs.checkSystem("test.plugin"));
}

TEST_F(PluginTest, Load_AlreadyLoaded_ReturnsTrue) {
    EXPECT_TRUE(ecs.loadPlugin(ecs.createPlugin("standalone").build()));
    const Plugin::ID plugin = ecs.getPluginID("standalone");

    ASSERT_NE(plugin, Plugin::INVALID_ID);
    EXPECT_TRUE(ecs.loadPlugin(ecs.createPlugin("standalone").build()));
    EXPECT_EQ(ecs.getPluginID("standalone"), plugin);
    EXPECT_EQ(ecs.getPluginCount(), 1);
}

TEST_F(PluginTest, Load_MissingPlugin_Fails) {
    EXPECT_FALSE(ecs.loadPlugin(ecs.createPlugin("missing").build()));
    EXPECT_EQ(ecs.getPluginCount(), 0);
}

TEST_F(PluginTest, Load_Dependent_LoadsDependency) {
    EXPECT_TRUE(ecs.loadPlugin(ecs.createPlugin("dependent").build()));

    EXPECT_TRUE(ecs.checkPlugin("dependent"));
    EXPECT_TRUE(ecs.checkPlugin("dependency"));
    EXPECT_EQ(ecs.getPluginCount(), 2);
    EXPECT_TRUE(ecs.checkSystem("test.plugin.dependency"));
    EXPECT_TRUE(ecs.checkSystem("test.plugin.dependent"));
}

TEST_F(PluginTest, LoadAll_ValidDirectory_LoadsEveryPlugin) {
    EXPECT_TRUE(ecs.loadPlugins());

    EXPECT_TRUE(ecs.checkPlugin("standalone"));
    EXPECT_TRUE(ecs.checkPlugin("dependent"));
    EXPECT_TRUE(ecs.checkPlugin("dependency"));
    EXPECT_EQ(ecs.getPluginCount(), 3);
}

TEST_F(PluginTest, Unload_ValidPlugin_UnloadsSystem) {
    EXPECT_TRUE(ecs.loadPlugin(ecs.createPlugin("standalone").build()));
    const Plugin::ID plugin = ecs.getPluginID("standalone");

    ASSERT_NE(plugin, Plugin::INVALID_ID);
    EXPECT_TRUE(ecs.unloadPlugin("standalone"));

    EXPECT_FALSE(ecs.checkPlugin(plugin));
    EXPECT_FALSE(ecs.checkPlugin("standalone"));
    EXPECT_EQ(ecs.getPluginCount(), 0);
    EXPECT_TRUE(ecs.submitSystem(
        ecs.createSystem("test.plugin").writes<HostPluginState>().requireFull().build([](System::Context&) {})));
}

TEST_F(PluginTest, Unload_Dependent_UnloadsDependency) {
    EXPECT_TRUE(ecs.loadPlugin(ecs.createPlugin("dependent").build()));
    EXPECT_TRUE(ecs.unloadPlugin("dependent"));

    EXPECT_EQ(ecs.getPluginCount(), 0);
    EXPECT_FALSE(ecs.checkSystem("test.plugin.dependency"));
    EXPECT_FALSE(ecs.checkSystem("test.plugin.dependent"));
}

TEST_F(PluginTest, Reload_AfterUnload_OK) {
    EXPECT_TRUE(ecs.loadPlugin(ecs.createPlugin("standalone").build()));
    EXPECT_TRUE(ecs.unloadPlugin("standalone"));
    EXPECT_EQ(ecs.getPluginCount(), 0);

    EXPECT_TRUE(ecs.loadPlugin(ecs.createPlugin("standalone").build()));
    EXPECT_TRUE(ecs.checkPlugin("standalone"));
    EXPECT_TRUE(ecs.checkSystem("test.plugin"));
    EXPECT_EQ(ecs.getPluginCount(), 1);
}
