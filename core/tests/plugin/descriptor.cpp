#include "rm/plugin/descriptor.hpp"

#include <gtest/gtest.h>

#include "rm/debug/exception.hpp"

using namespace rome;
using namespace rome::core;

TEST(PluginBuilder, Build_NoRange_AcceptsAnyVersion) {
    const Plugin::Descriptor descriptor = Plugin::Builder("test").build();

    EXPECT_EQ(descriptor.name, "test");
    EXPECT_EQ(descriptor.min, Plugin::Version::Zero());
    EXPECT_EQ(descriptor.max, Plugin::Version::Max());
}

TEST(PluginBuilder, Build_WithRange_OK) {
    const Plugin::Descriptor range = Plugin::Builder("test").setMinVersion("1.2.0").setMaxVersion("1.9.9").build();
    const Plugin::Descriptor exact = Plugin::Builder("test").setMinVersion("1.2.0").setMaxVersion("1.2.0").build();

    EXPECT_EQ(range.min.toString(), "1.2.0");
    EXPECT_EQ(range.max.toString(), "1.9.9");
    EXPECT_EQ(exact.min, exact.max);
}

TEST(PluginBuilder, SetVersion_Malformed_Throws) {
    Plugin::Builder builder("test");

    EXPECT_THROW(builder.setMinVersion("1.0"), Exception);
    EXPECT_THROW(builder.setMaxVersion("1.x.0"), Exception);
}

TEST(PluginBuilder, Build_InvertedRange_Throws) {
    Plugin::Builder builder("test");
    builder.setMinVersion("2.0.0").setMaxVersion("1.0.0");

    EXPECT_THROW(builder.build(), Exception);
}
