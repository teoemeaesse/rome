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
}  // namespace
RM_REFLECT_IMPL(HostPluginState, "HostPluginState", Fields().with<&Self::value>("value"));

namespace {
    class PluginTest : public ::testing::Test {
        protected:
        ECS ecs{RM_TEST_PLUGIN_DIR "/basic"};
    };

    class PluginFailureTest : public ::testing::Test {
        protected:
        void SetUp() override { ecs.submitComponent<HostPluginState>(); }

        ECS ecs{RM_TEST_PLUGIN_DIR "/failing"};
    };
}  // namespace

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

TEST_F(PluginTest, Load_VersionInRange_OK) {
    EXPECT_TRUE(ecs.loadPlugin(ecs.createPlugin("standalone").setMinVersion("1.0.0").setMaxVersion("1.0.0").build()));
    EXPECT_TRUE(ecs.loadPlugin(ecs.createPlugin("dependency").setMinVersion("0.9.0").setMaxVersion("1.9.9").build()));
    EXPECT_EQ(ecs.getPluginCount(), 2);
}

TEST_F(PluginTest, Load_VersionOutOfRange_Fails) {
    EXPECT_FALSE(ecs.loadPlugin(ecs.createPlugin("standalone").setMinVersion("1.0.1").build()));
    EXPECT_FALSE(ecs.loadPlugin(ecs.createPlugin("standalone").setMaxVersion("0.9.9").build()));
    EXPECT_EQ(ecs.getPluginCount(), 0);
}

TEST_F(PluginTest, Load_AlreadyLoadedOutOfRange_Fails) {
    EXPECT_TRUE(ecs.loadPlugin(ecs.createPlugin("standalone").build()));

    EXPECT_FALSE(ecs.loadPlugin(ecs.createPlugin("standalone").setMinVersion("2.0.0").build()));
    EXPECT_TRUE(ecs.checkPlugin("standalone"));
}

TEST_F(PluginTest, UnloadAll_Dependent_UnloadsBeforeDependency) {
    ecs.submitComponent<HostPluginState>();
    EXPECT_TRUE(ecs.loadPlugin(ecs.createPlugin("dependent").build()));

    ecs.unloadPlugins();

    // The dependent's unload hook revokes it if its dependency is still loaded
    EXPECT_FALSE(ecs.checkComponent<HostPluginState>());
    EXPECT_EQ(ecs.getPluginCount(), 0);
}

TEST(PluginDirectory, Load_CircularDependency_FailsBoth) {
    ECS ecs(RM_TEST_PLUGIN_DIR "/cycle");

    EXPECT_FALSE(ecs.loadPlugins());
    EXPECT_EQ(ecs.getPluginCount(), 0);
    EXPECT_FALSE(ecs.loadPlugin(ecs.createPlugin("ping").build()));
    EXPECT_EQ(ecs.getPluginCount(), 0);
}

TEST(PluginDirectory, Load_MissingDirectory_Fails) {
    ECS none;
    ECS missing("/missing/plugins");

    EXPECT_FALSE(none.loadPlugins());
    EXPECT_FALSE(none.loadPlugin(none.createPlugin("standalone").build()));
    EXPECT_FALSE(missing.loadPlugins());
    EXPECT_FALSE(missing.loadPlugin(missing.createPlugin("standalone").build()));
}

TEST_F(PluginFailureTest, Load_RefusingHook_RunsUnloadHook) {
    EXPECT_FALSE(ecs.loadPlugin(ecs.createPlugin("refusing").build()));

    EXPECT_FALSE(ecs.checkPlugin("refusing"));
    EXPECT_FALSE(ecs.checkComponent<HostPluginState>());
}

TEST_F(PluginFailureTest, Load_ThrowingHook_RunsUnloadHook) {
    EXPECT_FALSE(ecs.loadPlugin(ecs.createPlugin("throwing_load").build()));

    EXPECT_FALSE(ecs.checkPlugin("throwing_load"));
    EXPECT_FALSE(ecs.checkComponent<HostPluginState>());
}

TEST_F(PluginFailureTest, Load_MissingHook_Fails) {
    EXPECT_FALSE(ecs.loadPlugin(ecs.createPlugin("hookless").build()));
    EXPECT_EQ(ecs.getPluginCount(), 0);
}

TEST_F(PluginFailureTest, Unload_ThrowingHook_StillUnloads) {
    EXPECT_TRUE(ecs.loadPlugin(ecs.createPlugin("throwing_unload").build()));

    EXPECT_TRUE(ecs.unloadPlugin("throwing_unload"));
    EXPECT_EQ(ecs.getPluginCount(), 0);
    EXPECT_TRUE(ecs.loadPlugin(ecs.createPlugin("throwing_unload").build()));
}

TEST_F(PluginFailureTest, LoadAll_SomeFail_KeepsTheRest) {
    EXPECT_FALSE(ecs.loadPlugins());

    EXPECT_TRUE(ecs.checkPlugin("throwing_unload"));
    EXPECT_EQ(ecs.getPluginCount(), 1);
}
