#include "rm/ecs/group/group.hpp"

#include <gtest/gtest.h>

#include "ecs/support.hpp"
#include "rm/ecs/system/descriptor.hpp"

using namespace rome;
using namespace rome::core;

namespace {
    struct GroupA {
        u32 value;

        RM_REFLECT;
    };

    struct GroupB {
        u32 value;

        RM_REFLECT;
    };

    struct GroupC {
        u32 value;

        RM_REFLECT;
    };
}  // namespace
RM_REFLECT_IMPL(GroupA, "GroupA", Fields().with<&Self::value>("value"));
RM_REFLECT_IMPL(GroupB, "GroupB", Fields().with<&Self::value>("value"));
RM_REFLECT_IMPL(GroupC, "GroupC", Fields().with<&Self::value>("value"));

using GroupTest = WorldTest;

static void expectContains(const Group& group, std::initializer_list<Entity> present,
                           std::initializer_list<Entity> absent) {
    EXPECT_EQ(group.getSize(), present.size());
    for (const Entity entity : present) EXPECT_TRUE(group.contains(entity));
    for (const Entity entity : absent) EXPECT_FALSE(group.contains(entity));
}

template <Component::Component T, typename... Args>
static void addGroupComponent(Component::Registry& components, Entity entity, Args&&... args) {
    ASSERT_NE(components.emplace<T>(entity, std::forward<Args>(args)...), nullptr);
}

TEST_F(GroupTest, Constructors_FullOwning_OK) {
    System::Descriptor descriptor = System::Builder("movement", world)
                                        .reads<Position>()
                                        .writes<Velocity>()
                                        .requireFull()
                                        .build([](System::Context&) {});
    Group group(descriptor);

    EXPECT_TRUE(group.owning.test(components.getID<Position>()));
    EXPECT_TRUE(group.owning.test(components.getID<Velocity>()));
    EXPECT_TRUE(group.partial.none());
    EXPECT_TRUE(group.isEmpty());
}

TEST_F(GroupTest, Constructors_Partial_OK) {
    System::Descriptor descriptor = System::Builder("movement", world)
                                        .reads<Position>()
                                        .writes<Velocity>()
                                        .allowPartial()
                                        .build([](System::Context&) {});
    Group group(descriptor);

    EXPECT_TRUE(group.owning.test(components.getID<Velocity>()));
    EXPECT_TRUE(group.partial.test(components.getID<Position>()));
}

TEST_F(GroupTest, Constructors_NonOwning_OK) {
    System::Descriptor descriptor =
        System::Builder("watch", world).reads<Position, Velocity>().allowPartial().build([](System::Context&) {});
    Group group(descriptor);

    EXPECT_TRUE(group.owning.none());
    EXPECT_TRUE(group.partial.test(components.getID<Position>()));
    EXPECT_TRUE(group.partial.test(components.getID<Velocity>()));
}

TEST_F(GroupTest, AddRemoveEntity_Always_OK) {
    Group group(System::Builder("movement", world).writes<Position>().build([](System::Context&) {}));
    Entity entity = entities.create();

    group.addEntity(entity);

    EXPECT_TRUE(group.contains(entity));
    ASSERT_EQ(group.getSize(), 1);
    EXPECT_EQ(*group.getEntities()[entity.getIndex()], entity);

    group.removeEntity(entity);

    EXPECT_FALSE(group.contains(entity));
    EXPECT_TRUE(group.isEmpty());
}

TEST_F(GroupTest, RemoveEntity_Middle_KeepsMoved) {
    Group group(System::Builder("movement", world).writes<Position>().build([](System::Context&) {}));
    Entity first = entities.create();
    Entity second = entities.create();
    Entity third = entities.create();

    group.addEntity(first);
    group.addEntity(second);
    group.addEntity(third);
    group.removeEntity(second);

    EXPECT_TRUE(group.contains(first));
    EXPECT_FALSE(group.contains(second));
    EXPECT_TRUE(group.contains(third));
    ASSERT_EQ(group.getSize(), 2);

    group.removeEntity(third);

    EXPECT_TRUE(group.contains(first));
    EXPECT_FALSE(group.contains(third));
    EXPECT_EQ(group.getSize(), 1);
}

TEST_F(GroupTest, AddRemoveEntity_WithMatchingArchetype_OK) {
    Group group(System::Builder("movement", world).writes<Position>().requireFull().build([](System::Context&) {}));
    Entity entity = entities.create();
    ASSERT_NE(components.emplace<Position>(entity, 1.0f, 2.0f), nullptr);

    group.addEntityOwned(entity);

    EXPECT_TRUE(group.contains(entity));
    EXPECT_EQ(group.getSize(), 1);

    group.removeEntityOwned(entity);

    EXPECT_FALSE(group.contains(entity));
    EXPECT_TRUE(group.isEmpty());
}

TEST_F(GroupTest, ToString_WithRegisteredComponents_OK) {
    Group group(System::Builder("movement", world)
                    .reads<Position>()
                    .writes<Velocity>()
                    .allowPartial()
                    .build([](System::Context&) {}));

    EXPECT_NE(group.toString().find("+Velocity"), std::string::npos);
    EXPECT_NE(group.toString().find("~Position"), std::string::npos);
}

TEST_F(GroupTest, MixedGroups_AllArchetypes_MatchExpected) {
    Entity a = entities.create();
    addGroupComponent<GroupA>(components, a, 1);

    Entity b = entities.create();
    addGroupComponent<GroupB>(components, b, 2);

    Entity c = entities.create();
    addGroupComponent<GroupC>(components, c, 3);

    Entity ab = entities.create();
    addGroupComponent<GroupA>(components, ab, 4);
    addGroupComponent<GroupB>(components, ab, 5);

    Entity ac = entities.create();
    addGroupComponent<GroupA>(components, ac, 6);
    addGroupComponent<GroupC>(components, ac, 7);

    Entity bc = entities.create();
    addGroupComponent<GroupB>(components, bc, 8);
    addGroupComponent<GroupC>(components, bc, 9);

    Entity abc = entities.create();
    addGroupComponent<GroupA>(components, abc, 10);
    addGroupComponent<GroupB>(components, abc, 11);
    addGroupComponent<GroupC>(components, abc, 12);

    EXPECT_TRUE(systems.submit(
        System::Builder("fullAB", world).reads<GroupA>().writes<GroupB>().requireFull().build([](System::Context&) {
        })));
    EXPECT_TRUE(systems.submit(
        System::Builder("partialAC", world).reads<GroupC>().writes<GroupA>().allowPartial().build([](System::Context&) {
        })));
    EXPECT_TRUE(systems.submit(
        System::Builder("nonOwningBC", world).reads<GroupB, GroupC>().allowPartial().build([](System::Context&) {})));
    System::ID fullAB = systems.getID("fullAB");
    System::ID partialAC = systems.getID("partialAC");
    System::ID nonOwningBC = systems.getID("nonOwningBC");

    expectContains(systems.getGroup(fullAB), {ab, abc}, {a, b, c, ac, bc});
    expectContains(systems.getGroup(partialAC), {ac, abc}, {a, b, c, ab, bc});
    expectContains(systems.getGroup(nonOwningBC), {bc, abc}, {a, b, c, ab, ac});
}

TEST_F(GroupTest, MixedGroups_ComponentChanges_UpdateExpected) {
    EXPECT_TRUE(systems.submit(
        System::Builder("fullAB", world).reads<GroupA>().writes<GroupB>().requireFull().build([](System::Context&) {
        })));
    EXPECT_TRUE(systems.submit(
        System::Builder("partialAC", world).reads<GroupC>().writes<GroupA>().allowPartial().build([](System::Context&) {
        })));
    EXPECT_TRUE(systems.submit(
        System::Builder("nonOwningBC", world).reads<GroupB, GroupC>().allowPartial().build([](System::Context&) {})));
    System::ID fullAB = systems.getID("fullAB");
    System::ID partialAC = systems.getID("partialAC");
    System::ID nonOwningBC = systems.getID("nonOwningBC");

    Entity entity = entities.create();

    addGroupComponent<GroupA>(components, entity, 1);
    systems.updateEntity(entity);
    expectContains(systems.getGroup(fullAB), {}, {entity});
    expectContains(systems.getGroup(partialAC), {}, {entity});
    expectContains(systems.getGroup(nonOwningBC), {}, {entity});

    addGroupComponent<GroupB>(components, entity, 2);
    systems.updateEntity(entity);
    expectContains(systems.getGroup(fullAB), {entity}, {});
    expectContains(systems.getGroup(partialAC), {}, {entity});
    expectContains(systems.getGroup(nonOwningBC), {}, {entity});

    addGroupComponent<GroupC>(components, entity, 3);
    systems.updateEntity(entity);
    expectContains(systems.getGroup(fullAB), {entity}, {});
    expectContains(systems.getGroup(partialAC), {entity}, {});
    expectContains(systems.getGroup(nonOwningBC), {entity}, {});

    components.remove<GroupA>(entity);
    systems.updateEntity(entity);
    expectContains(systems.getGroup(fullAB), {}, {entity});
    expectContains(systems.getGroup(partialAC), {}, {entity});
    expectContains(systems.getGroup(nonOwningBC), {entity}, {});

    components.remove<GroupC>(entity);
    systems.updateEntity(entity);
    expectContains(systems.getGroup(fullAB), {}, {entity});
    expectContains(systems.getGroup(partialAC), {}, {entity});
    expectContains(systems.getGroup(nonOwningBC), {}, {entity});
}
