#include "rm/plugin/library.hpp"

#include <gtest/gtest.h>

using namespace rome;
using namespace rome::core;

TEST(PluginLibrary, Open_ValidFile_StoresMetadata) {
    std::unique_ptr<Plugin::Library> library =
        Plugin::Library::open(Plugin::Manifest{.name = "standalone"}, RM_TEST_PLUGIN_FILE);

    ASSERT_NE(library, nullptr);
    EXPECT_EQ(library->getManifest().name, "standalone");
    EXPECT_EQ(library->getPath(), RM_TEST_PLUGIN_FILE);
}

TEST(PluginLibrary, Open_MissingFile_ReturnsNullptr) {
    EXPECT_EQ(Plugin::Library::open(Plugin::Manifest{.name = "missing"}, "/missing/plugin"), nullptr);
}
