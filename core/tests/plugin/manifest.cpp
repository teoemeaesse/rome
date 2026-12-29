#include "rm/plugin/manifest.hpp"

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

using namespace rome;
using namespace rome::core;
using Plugin::Manifest;
using Plugin::Version;

TEST(PluginVersion, FromString_Valid_RoundTrips) {
    for (const char* text : {"0.0.0", "1.2.3", "10.20.30", "4294967295.0.4294967295"}) {
        const std::optional<Version> version = Version::fromString(text);

        ASSERT_TRUE(version.has_value()) << "rejected '" << text << "'";
        EXPECT_EQ(version->toString(), text);
    }
}

TEST(PluginVersion, FromString_Malformed_ReturnsNullopt) {
    for (const char* text : {"",       "1",      "1.",     "1.2",     "1.2.",   "1.2.0.",         "1..0",
                             ".1.2",   "...",    "a.b.c",  "1.x.0",   "-1.0.0", "1.-2.0",         "+1.0.0",
                             " 1.0.0", "1. 2.0", "1.2.3 ", "1.2.3.4", "1.2.3a", "4294967296.0.0", "1.2.4294967296"})
        EXPECT_FALSE(Version::fromString(text).has_value()) << "accepted '" << text << "'";
}

TEST(PluginVersion, FromString_UnterminatedView_StopsAtEnd) {
    const std::optional<Version> version = Version::fromString(std::string_view("1.2.345", 5));

    ASSERT_TRUE(version.has_value());
    EXPECT_EQ(version->toString(), "1.2.3");
}

TEST(PluginVersion, Comparison_Always_OrdersByMajorMinorPatch) {
    const char* const ascending[] = {"0.0.0", "0.0.9", "0.1.0", "1.2.3", "1.2.4", "1.9.0", "1.10.0", "2.0.0"};

    for (u64 i = 1; i < std::size(ascending); i++)
        EXPECT_LT(*Version::fromString(ascending[i - 1]), *Version::fromString(ascending[i]));
    EXPECT_EQ(Version::fromString("0.0.0"), Version::Zero());
    EXPECT_LT(*Version::fromString("2.0.0"), Version::Max());
}

TEST(PluginManifest, FromJson_AllFields_OK) {
    const std::optional<Manifest> manifest = Manifest::fromJson(nlohmann::json::parse(R"({
        "name": "rome-test",
        "uuid": "c0a3b3ac-23d7-11b2-b81b-310915aec564",
        "version": {"major": 3, "minor": 2, "patch": 1},
        "author": "someone",
        "date": "2026-05-31",
        "description": "a plugin",
        "digest": "87aeb4eb9ab4ee86cdb973e647e50dc9"
    })"));

    ASSERT_TRUE(manifest.has_value());
    EXPECT_EQ(manifest->name, "rome-test");
    EXPECT_EQ(manifest->uuid.toString(), "c0a3b3ac-23d7-11b2-b81b-310915aec564");
    EXPECT_EQ(manifest->version.toString(), "3.2.1");
    EXPECT_EQ(manifest->author, "someone");
    EXPECT_EQ(manifest->date, "2026-05-31");
    EXPECT_EQ(manifest->description, "a plugin");
    EXPECT_EQ(manifest->digest, "87aeb4eb9ab4ee86cdb973e647e50dc9");
}

TEST(PluginManifest, FromJson_OnlyName_UsesDefaults) {
    const std::optional<Manifest> manifest = Manifest::fromJson(nlohmann::json::parse(R"({"name": "rome-test"})"));

    ASSERT_TRUE(manifest.has_value());
    EXPECT_EQ(manifest->version, Version::Zero());
    EXPECT_EQ(manifest->uuid, UUID::Nil());
}

TEST(PluginManifest, FromJson_InvalidName_ReturnsNullopt) {
    for (const char* text : {R"({})", R"({"name": ""})", R"({"name": "."})", R"({"name": ".."})",
                             R"({"name": "../escape"})", R"({"name": "a\\b"})", R"({"name": 1})"})
        EXPECT_FALSE(Manifest::fromJson(nlohmann::json::parse(text)).has_value()) << "accepted " << text;
}

TEST(PluginManifest, FromJson_InvalidField_ReturnsNullopt) {
    for (const char* text : {R"({"name": "a", "version": "1.0.0"})", R"({"name": "a", "version": {"major": -1}})",
                             R"({"name": "a", "uuid": "1234"})", R"([])"})
        EXPECT_FALSE(Manifest::fromJson(nlohmann::json::parse(text)).has_value()) << "accepted " << text;
}
