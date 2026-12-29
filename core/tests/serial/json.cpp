#include "rm/serial/json.hpp"

#include <gtest/gtest.h>

#include <limits>
#include <nlohmann/json.hpp>

#include "rm/reflection/external/primitives.hpp"
#include "rm/reflection/external/string.hpp"
#include "rm/reflection/external/uuid.hpp"
#include "rm/reflection/traits/field.hpp"

using namespace rome;
using namespace rome::core;

namespace {
    struct Inner {
        i32 value = 1;
        UUID uuid = UUID::Nil();

        RM_REFLECT;
    };

    struct Outer {
        std::string name = "default";
        f32 scale = 1.0f;
        b8 active = false;
        Inner inner;

        RM_REFLECT;
    };

    struct Fieldless {
        RM_REFLECT;
    };

    template <typename T>
    b8 readJson(const std::string& text, T& value) {
        const nlohmann::json json = nlohmann::json::parse(text);
        Serial::JsonReader reader(json);
        return Serial::read(reader, value);
    }
}  // namespace
RM_REFLECT_IMPL(Inner, "Inner", Fields().with<&Self::value>("value").with<&Self::uuid>("uuid"));
RM_REFLECT_IMPL(
    Outer, "Outer",
    Fields().with<&Self::name>("name").with<&Self::scale>("scale").with<&Self::active>("active").with<&Self::inner>(
        "inner"));
RM_REFLECT_IMPL(Fieldless, "Fieldless");

TEST(JsonReader, PushPop_NestedKeys_MovesBetweenNodes) {
    const nlohmann::json json = nlohmann::json::parse(R"({"a": {"b": 7}, "c": 8})");
    Serial::JsonReader reader(json);
    u64 value = 0;

    EXPECT_TRUE(reader.isBranch());
    ASSERT_TRUE(reader.push("a"));
    EXPECT_TRUE(reader.isBranch());
    ASSERT_TRUE(reader.push("b"));
    EXPECT_FALSE(reader.isBranch());
    EXPECT_TRUE(reader.read(value));
    EXPECT_EQ(value, 7);

    reader.pop();
    reader.pop();
    ASSERT_TRUE(reader.push("c"));
    EXPECT_TRUE(reader.read(value));
    EXPECT_EQ(value, 8);
}

TEST(JsonReader, Push_MissingKeyOrLeaf_StaysOnNode) {
    const nlohmann::json json = nlohmann::json::parse(R"({"a": 7})");
    Serial::JsonReader reader(json);
    u64 value = 0;

    EXPECT_FALSE(reader.push("missing"));
    ASSERT_TRUE(reader.push("a"));
    EXPECT_FALSE(reader.push("a"));
    EXPECT_TRUE(reader.read(value));
    EXPECT_EQ(value, 7);
}

TEST(JsonReader, Pop_AtRoot_StaysOnRoot) {
    const nlohmann::json json = nlohmann::json::parse(R"({"a": 7})");
    Serial::JsonReader reader(json);

    reader.pop();

    EXPECT_TRUE(reader.push("a"));
}

TEST(JsonReader, Read_SignedNumberIntoUnsigned_ChecksValue) {
    const nlohmann::json positive = i64{5};
    const nlohmann::json negative = i64{-5};
    u64 value = 0;

    EXPECT_TRUE(Serial::JsonReader(positive).read(value));
    EXPECT_EQ(value, 5);
    EXPECT_FALSE(Serial::JsonReader(negative).read(value));
    EXPECT_EQ(value, 5);
}

template <typename T>
class SerialIntegerTest : public ::testing::Test {};
using Integers = ::testing::Types<u8, u16, u32, u64, i8, i16, i32, i64>;
TYPED_TEST_SUITE(SerialIntegerTest, Integers);

TYPED_TEST(SerialIntegerTest, Read_Limits_OK) {
    using Limits = std::numeric_limits<TypeParam>;
    TypeParam value = 1;

    EXPECT_TRUE(readJson(std::to_string(Limits::min()), value));
    EXPECT_EQ(value, Limits::min());
    EXPECT_TRUE(readJson(std::to_string(Limits::max()), value));
    EXPECT_EQ(value, Limits::max());
}

TYPED_TEST(SerialIntegerTest, Read_OutOfRange_Fails) {
    using Limits = std::numeric_limits<TypeParam>;
    TypeParam value = 1;

    // The last digit of every limit is below 9
    std::string above = std::to_string(Limits::max());
    above.back()++;
    std::string below = std::is_unsigned_v<TypeParam> ? "-1" : std::to_string(Limits::min());
    if (std::is_signed_v<TypeParam>) below.back()++;

    EXPECT_FALSE(readJson(above, value));
    EXPECT_FALSE(readJson(below, value));
    EXPECT_EQ(value, 1);
}

TYPED_TEST(SerialIntegerTest, Read_WrongKind_Fails) {
    TypeParam value = 1;

    for (const char* text : {"1.5", "2.0", "true", "\"2\"", "null", "[2]", "{}"})
        EXPECT_FALSE(readJson(text, value)) << "accepted " << text;
    EXPECT_EQ(value, 1);
}

TEST(Serial, Read_Floats_AcceptAnyNumber) {
    f32 narrow = 0;
    f64 wide = 0;

    EXPECT_TRUE(readJson("1.5", narrow));
    EXPECT_FLOAT_EQ(narrow, 1.5f);
    EXPECT_TRUE(readJson("-3", wide));
    EXPECT_DOUBLE_EQ(wide, -3.0);
    EXPECT_FALSE(readJson("\"1.5\"", wide));
    EXPECT_FALSE(readJson("true", wide));
}

TEST(Serial, Read_BooleanAndString_RejectOtherKinds) {
    b8 boolean = false;
    std::string string;

    EXPECT_TRUE(readJson("true", boolean));
    EXPECT_TRUE(boolean);
    EXPECT_FALSE(readJson("1", boolean));
    EXPECT_TRUE(readJson("\"text\"", string));
    EXPECT_EQ(string, "text");
    EXPECT_FALSE(readJson("1", string));
}

TEST(Serial, Read_NestedStruct_FillsEveryField) {
    Outer outer;

    ASSERT_TRUE(readJson(R"({
        "name": "outer",
        "scale": 2.5,
        "active": true,
        "inner": {"value": -4, "uuid": "c0a3b3ac-23d7-11b2-b81b-310915aec564"}
    })",
                         outer));
    EXPECT_EQ(outer.name, "outer");
    EXPECT_FLOAT_EQ(outer.scale, 2.5f);
    EXPECT_TRUE(outer.active);
    EXPECT_EQ(outer.inner.value, -4);
    EXPECT_EQ(outer.inner.uuid.toString(), "c0a3b3ac-23d7-11b2-b81b-310915aec564");
}

TEST(Serial, Read_MissingAndUnknownKeys_KeepsDefaults) {
    Outer outer;

    ASSERT_TRUE(readJson(R"({"scale": 2.5, "unknown": [1, 2]})", outer));
    EXPECT_EQ(outer.name, "default");
    EXPECT_FLOAT_EQ(outer.scale, 2.5f);
    EXPECT_FALSE(outer.active);
    EXPECT_EQ(outer.inner.value, 1);
}

TEST(Serial, Read_InvalidField_Fails) {
    for (const char* text : {R"({"name": 1})", R"({"inner": 1})", R"({"inner": {"value": "1"}})",
                             R"({"inner": {"uuid": "not-a-uuid"}})", "[]", "null"}) {
        Outer outer;
        EXPECT_FALSE(readJson(text, outer)) << "accepted " << text;
    }
}

TEST(Serial, Read_TypeWithoutFields_Fails) {
    Fieldless fieldless;

    EXPECT_FALSE(readJson("{}", fieldless));
}
