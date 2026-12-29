#include "rm/reflection/uuid.hpp"

#include <gtest/gtest.h>

using namespace rome;
using namespace rome::core;

TEST(UUID, FromString_Canonical_RoundTrips) {
    constexpr const char* TEXT = "c0a3b3ac-23d7-11b2-b81b-310915aec564";
    const std::optional<UUID> uuid = UUID::fromString(TEXT);

    ASSERT_TRUE(uuid.has_value());
    EXPECT_EQ(uuid->toString(), TEXT);
    EXPECT_EQ(uuid->getVersion(), 1);
}

TEST(UUID, FromString_Uppercase_IsSameUUID) {
    const std::optional<UUID> upper = UUID::fromString("C0A3B3AC-23D7-11B2-B81B-310915AEC564");

    ASSERT_TRUE(upper.has_value());
    EXPECT_EQ(upper, UUID::fromString("c0a3b3ac-23d7-11b2-b81b-310915aec564"));
}

TEST(UUID, FromString_Malformed_ReturnsNullopt) {
    for (const char* text : {
             "",
             "c0a3b3ac",
             "c0a3b3ac-23d7-11b2-b81b-310915aec56",
             "c0a3b3ac-23d7-11b2-b81b-310915aec5644",
             "c0a3b3ac23d7-11b2-b81b-310915aec564-",
             "c0a3b3ac_23d7-11b2-b81b-310915aec564",
             "c0a3b3a-c23d7-11b2-b81b-310915aec564",
             "g0a3b3ac-23d7-11b2-b81b-310915aec564",
             "c0a3b3ac-23d7-11b2-b81b-310915aec56 ",
             "{0a3b3ac-23d7-11b2-b81b-310915aec56}",
         })
        EXPECT_FALSE(UUID::fromString(text).has_value()) << "accepted '" << text << "'";
}

TEST(UUID, V8_KnownNames_AreStable) {
    EXPECT_EQ(UUID::V8("Position").toString(), "6ca66803-a365-8afe-b06d-62d03f14c60a");
    EXPECT_EQ(UUID::V8("Velocity").toString(), "d740f02c-3265-8af4-b7fb-5dc7ef67fb2a");
    EXPECT_EQ(UUID::V8("").toString(), "6c62272e-07bb-8142-a2b8-21756295c58d");
    EXPECT_EQ(UUID::V8("Position").getVersion(), 8);
}

TEST(UUID, V1_Repeated_IsUnique) {
    const UUID first = UUID::V1();
    const UUID second = UUID::V1();

    EXPECT_EQ(first.getVersion(), 1);
    EXPECT_NE(first, second);
    EXPECT_EQ(UUID::fromString(first.toString()), first);
}

TEST(UUID, Nil_Always_IsZero) {
    EXPECT_EQ(UUID::Nil().toString(), "00000000-0000-0000-0000-000000000000");
    EXPECT_NE(UUID::Nil(), UUID::V1());
}
