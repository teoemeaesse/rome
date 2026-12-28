#include <gtest/gtest.h>

#include "rm/reflection/external/primitives.hpp"
#include "rm/reflection/external/string.hpp"
#include "rm/reflection/traits/field.hpp"

using namespace rome;
using namespace rome::core;

namespace {
    struct SimpleStruct {
        i32 integer = 3;
        f32 floating = 3.14f;
        std::string name = "Hello, world!";

        RM_REFLECT;
    };

    class StandardLayoutClass {
        private:
        byte randomByte = 'Z';

        RM_REFLECT;
    };
}  // namespace
RM_REFLECT_IMPL(SimpleStruct, "SimpleStruct",
                Fields().with<&Self::integer>("integer").with<&Self::floating>("floating").with<&Self::name>("name"));
RM_REFLECT_IMPL(StandardLayoutClass, "StandardLayoutClass", Fields().with<&Self::randomByte>("randomByte"));

TEST(Fields, Find_StructFields_HaveTypesAndValues) {
    const Type& type = Reflect::reflect<SimpleStruct>();
    const Fields& fields = type.getTrait<Fields>();
    SimpleStruct instance;

    EXPECT_EQ(std::distance(fields.begin(), fields.end()), 3);

    const Field* integer = fields.find("integer");
    ASSERT_NE(integer, nullptr);
    EXPECT_EQ(integer->getType().getUUID(), Type::getUUID<i32>());
    EXPECT_EQ(*integer->getValue<i32>(&instance), 3);

    const Field* floating = fields.find("floating");
    ASSERT_NE(floating, nullptr);
    EXPECT_EQ(floating->getType().getUUID(), Type::getUUID<f32>());
    EXPECT_FLOAT_EQ(*floating->getValue<f32>(&instance), 3.14f);

    const Field* name = fields.find("name");
    ASSERT_NE(name, nullptr);
    EXPECT_EQ(name->getType().getUUID(), Type::getUUID<std::string>());
    EXPECT_EQ(*name->getValue<std::string>(&instance), "Hello, world!");
}

TEST(Fields, Find_PrivateField_HasTypeAndValue) {
    const Type& type = Reflect::reflect<StandardLayoutClass>();
    const Fields& fields = type.getTrait<Fields>();
    StandardLayoutClass instance;

    EXPECT_EQ(std::distance(fields.begin(), fields.end()), 1);

    const Field* randomByte = fields.find("randomByte");
    ASSERT_NE(randomByte, nullptr);
    EXPECT_EQ(randomByte->getType().getUUID(), Type::getUUID<byte>());
    EXPECT_EQ(*randomByte->getValue<byte>(&instance), 'Z');
}

TEST(Fields, Find_MissingField_ReturnsNullptr) {
    const Type& type = Reflect::reflect<SimpleStruct>();

    EXPECT_EQ(type.getTrait<Fields>().find("missing"), nullptr);
}

TEST(Field, GetValue_Write_UpdatesObject) {
    Type& type = Reflect::reflect<SimpleStruct>();
    Field* integer = type.getTrait<Fields>().find("integer");
    SimpleStruct instance;

    ASSERT_NE(integer, nullptr);
    *integer->getValue<i32>(&instance) = 42;

    EXPECT_EQ(instance.integer, 42);
}
