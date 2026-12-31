#include <gtest/gtest.h>

#include "ecs/support.hpp"
#include "rm/ecs/component/registry.hpp"

using namespace rome;
using namespace rome::core;

namespace {
    class ComponentTest : public ::testing::Test {
        protected:
        Entity::Registry entities;
        const Entity e1 = entities.create();
        const Entity e2 = entities.create();
    };
}  // namespace

using ComponentPoolTest = ComponentTest;
using ComponentRegistryTest = ComponentTest;

TEST_F(ComponentPoolTest, Constructors_DefaultMove_OK) {
    Component::Pool<Position> pool;
    pool.emplace(e1, 1.0f, 2.0f);

    Component::Pool<Position> moved(std::move(pool));

    ASSERT_NE(moved.get(e1), nullptr);
    EXPECT_FLOAT_EQ(moved.get(e1)->x, 1.0f);
}

TEST_F(ComponentPoolTest, Assignment_DefaultMove_OK) {
    Component::Pool<Position> pool;
    pool.emplace(e1, 1.0f, 2.0f);
    Component::Pool<Position> target;
    target.emplace(e2, 3.0f, 4.0f);

    target = std::move(pool);

    ASSERT_NE(target.get(e1), nullptr);
    EXPECT_FLOAT_EQ(target.get(e1)->x, 1.0f);
    EXPECT_EQ(target.get(e2), nullptr);
}

TEST_F(ComponentPoolTest, Get_InBounds_ReturnsComponent) {
    Component::Pool<Position> pool;
    pool.emplace(e1, 1.0f, -2.0f);
    pool.emplace(e2, 3.0f, 1.0f);

    Position* pos0 = pool.get(e1);
    EXPECT_FLOAT_EQ(pos0->x, 1.0f);
    EXPECT_FLOAT_EQ(pos0->y, -2.0f);
    const Position* pos1 = pool.get(e2);
    EXPECT_FLOAT_EQ(pos1->x, 3.0f);
    EXPECT_FLOAT_EQ(pos1->y, 1.0f);
}

TEST_F(ComponentPoolTest, Get_OutOfBounds_ReturnsNullptr) {
    Component::Pool<Position> pool;
    pool.emplace(e1, 1.0f, -2.0f);

    const Position* pos = pool.get(e2);
    EXPECT_EQ(pos, nullptr);
}

TEST_F(ComponentPoolTest, Insert_Always_OK) {
    Component::Pool<Position> pool;

    pool.insert(e1, Position(1.0f, -1.0f));
    Position* pos0 = pool.get(e1);
    EXPECT_FLOAT_EQ(pos0->x, 1.0f);
    EXPECT_FLOAT_EQ(pos0->y, -1.0f);
    pool.insert(e1, Position(2.0f, -3.0f));
    EXPECT_FLOAT_EQ(pos0->x, 1.0f);
    EXPECT_FLOAT_EQ(pos0->y, -1.0f);

    pool.insert(e2, Position(0.0f, 0.0f));
    Position* pos1 = pool.get(e2);
    pos0 = pool.get(e1);
    EXPECT_FLOAT_EQ(pos1->x, 0.0f);
    EXPECT_FLOAT_EQ(pos1->y, 0.0f);
    EXPECT_FLOAT_EQ(pos0->x, 1.0f);
    EXPECT_FLOAT_EQ(pos0->y, -1.0f);
}

TEST_F(ComponentPoolTest, Emplace_Always_OK) {
    Component::Pool<Position> pool;

    pool.emplace(e1, 1.0f, -1.0f);
    Position* pos0 = pool.get(e1);
    EXPECT_FLOAT_EQ(pos0->x, 1.0f);
    EXPECT_FLOAT_EQ(pos0->y, -1.0f);
    pool.emplace(e1, 2.0f, -3.0f);
    EXPECT_FLOAT_EQ(pos0->x, 1.0f);
    EXPECT_FLOAT_EQ(pos0->y, -1.0f);

    pool.emplace(e2, 0.0f, 0.0f);
    Position* pos1 = pool.get(e2);
    pos0 = pool.get(e1);
    EXPECT_FLOAT_EQ(pos1->x, 0.0f);
    EXPECT_FLOAT_EQ(pos1->y, 0.0f);
    EXPECT_FLOAT_EQ(pos0->x, 1.0f);
    EXPECT_FLOAT_EQ(pos0->y, -1.0f);
}

TEST_F(ComponentPoolTest, Remove_Always_OK) {
    Component::Pool<Position> pool;

    EXPECT_FALSE(pool.contains(e1));
    pool.remove(e1);

    pool.emplace(e1, 1.0f, -1.0f);
    EXPECT_TRUE(pool.contains(e1));

    Position* pos0 = pool.get(e1);
    EXPECT_FLOAT_EQ(pos0->x, 1.0f);
    EXPECT_FLOAT_EQ(pos0->y, -1.0f);
    pool.emplace(e1, 2.0f, -3.0f);
    EXPECT_FLOAT_EQ(pos0->x, 1.0f);
    EXPECT_FLOAT_EQ(pos0->y, -1.0f);

    pool.remove(e1);
    EXPECT_FALSE(pool.contains(e1));
    EXPECT_EQ(pool.get(e1), nullptr);
    pool.remove(e1);
}

TEST_F(ComponentPoolTest, GetData_Always_OK) {
    Component::Pool<Position> pool;

    pool.emplace(e1, 1.0f, 127.0f);

    auto pair = pool.getData();
    Position* pos = pair.first;
    EXPECT_FLOAT_EQ(pos->x, 1.0f);
    EXPECT_FLOAT_EQ(pos->y, 127.0f);
    EXPECT_EQ(pair.second, 1);

    pos->x = -5.0f;
    const Position* updatedPos = pool.get(e1);
    EXPECT_FLOAT_EQ(updatedPos->x, -5.0f);
    EXPECT_FLOAT_EQ(updatedPos->y, 127.0f);
}

TEST_F(ComponentPoolTest, Iterator_Always_OK) {
    Component::Pool<Position> pool;

    for (i32 i = 0; i < 150; i++) {
        pool.emplace(entities.create(), (f32)i, 0);
    }

    i32 i = 0;
    for (Position p : pool) {
        EXPECT_FLOAT_EQ(p.x, (f32)i++);
    }
    EXPECT_EQ(i, 150);
}

TEST_F(ComponentRegistryTest, Submit_DuplicateComponent_OK) {
    Component::Registry registry;

    EXPECT_TRUE(registry.submit<Position>());
    Component::ID id0 = registry.getID<Position>();
    EXPECT_FALSE(registry.submit<Position>());
    Component::ID id1 = registry.getID<Position>();

    EXPECT_NE(id0, Component::INVALID_ID);
    EXPECT_EQ(id0, id1);
    EXPECT_EQ(registry.getSize(), 1);
}

TEST_F(ComponentRegistryTest, Submit_DifferentComponents_DifferentIDs) {
    Component::Registry registry;

    EXPECT_TRUE(registry.submit<Position>());
    EXPECT_TRUE(registry.submit<Velocity>());
    Component::ID positionID = registry.getID<Position>();
    Component::ID velocityID = registry.getID<Velocity>();

    EXPECT_NE(positionID, Component::INVALID_ID);
    EXPECT_NE(velocityID, Component::INVALID_ID);
    EXPECT_NE(positionID, velocityID);
    EXPECT_EQ(registry.getSize(), 2);
}

TEST_F(ComponentRegistryTest, Check_SubmittedComponent_OK) {
    Component::Registry registry;

    EXPECT_FALSE(registry.check<Position>());
    EXPECT_TRUE(registry.submit<Position>());
    EXPECT_TRUE(registry.check<Position>());
    EXPECT_FALSE(registry.submit<Position>());
    registry.revoke<Position>();
    EXPECT_FALSE(registry.check<Position>());
    EXPECT_EQ(registry.getID<Position>(), Component::INVALID_ID);
}

TEST_F(ComponentRegistryTest, GetName_InBounds_OK) {
    Component::Registry registry;

    EXPECT_TRUE(registry.submit<Position>());
    Component::ID id = registry.getID<Position>();

    EXPECT_EQ(registry.getName(id), "Position");
}

TEST_F(ComponentRegistryTest, GetName_OutOfBounds_Empty) {
    Component::Registry registry;

    Component::ID id = Component::INVALID_ID;

    EXPECT_TRUE(registry.getName(id).empty());
}

TEST_F(ComponentRegistryTest, GetPool_InBounds_OK) {
    Component::Registry registry;

    EXPECT_TRUE(registry.submit<Position>());

    EXPECT_NE(registry.getPool<Position>(), nullptr);
}

TEST_F(ComponentRegistryTest, GetPool_OutOfBounds_ReturnsNullptr) {
    Component::Registry registry;

    EXPECT_EQ(registry.getPool<Position>(), nullptr);
}

TEST_F(ComponentRegistryTest, Insert_Always_OK) {
    Component::Registry registry;

    ASSERT_TRUE(registry.submit<Position>());

    Position* pos0 = registry.insert<Position>(e1, Position{1.0f, -2.0f});
    ASSERT_NE(pos0, nullptr);
    EXPECT_FLOAT_EQ(pos0->x, 1.0f);
    EXPECT_FLOAT_EQ(pos0->y, -2.0f);

    const Position* pos1 = registry.get<Position>(e1);
    ASSERT_NE(pos1, nullptr);
    EXPECT_FLOAT_EQ(pos1->x, 1.0f);
    EXPECT_FLOAT_EQ(pos1->y, -2.0f);

    EXPECT_EQ(registry.get<Position>(e2), nullptr);
}

TEST_F(ComponentRegistryTest, Emplace_Always_OK) {
    Component::Registry registry;

    ASSERT_TRUE(registry.submit<Position>());

    Position* pos0 = registry.emplace<Position>(e1, 3.0f, 4.0f);
    ASSERT_NE(pos0, nullptr);
    EXPECT_FLOAT_EQ(pos0->x, 3.0f);
    EXPECT_FLOAT_EQ(pos0->y, 4.0f);

    const Position* pos1 = registry.get<Position>(e1);
    ASSERT_NE(pos1, nullptr);
    EXPECT_FLOAT_EQ(pos1->x, 3.0f);
    EXPECT_FLOAT_EQ(pos1->y, 4.0f);

    EXPECT_EQ(registry.get<Position>(e2), nullptr);
}

TEST_F(ComponentRegistryTest, Get_Always_OK) {
    Component::Registry registry;

    const Position* p = registry.emplace<Position>(e1, 1.0f, 2.0f);
    EXPECT_NE(p, nullptr);
    EXPECT_FLOAT_EQ(p->x, 1.0f);
    EXPECT_FLOAT_EQ(p->y, 2.0f);

    EXPECT_EQ(registry.get<Position>(e2), nullptr);
}

TEST_F(ComponentRegistryTest, Has_Always_OK) {
    Component::Registry registry;

    const Position* p = registry.emplace<Position>(e1, 5.0f, 6.0f);
    EXPECT_NE(p, nullptr);

    EXPECT_TRUE(registry.has<Position>(e1));
    EXPECT_FALSE(registry.has<Position>(e2));
}

TEST_F(ComponentRegistryTest, Contains_WiderSetExtraBitsZero_ReturnsTrue) {
    Component::Registry registry;
    ASSERT_NE(registry.emplace<Position>(e1, 1.0f, 2.0f), nullptr);
    BitSet<> components{registry.getID<Position>()};
    components.resize(1024);

    EXPECT_TRUE(registry.contains(e1, components));
}

TEST_F(ComponentRegistryTest, Contains_WiderSetExtraBitSet_ReturnsFalse) {
    Component::Registry registry;
    ASSERT_NE(registry.emplace<Position>(e1, 1.0f, 2.0f), nullptr);
    const BitSet<> components{registry.getID<Position>(), 600};

    EXPECT_FALSE(registry.contains(e1, components));
}

TEST_F(ComponentRegistryTest, Remove_Always_OK) {
    Component::Registry registry;

    EXPECT_FALSE(registry.has<Position>(e1));
    registry.remove<Position>(e1);

    const Position* p = registry.emplace<Position>(e1, 1.0f, -1.0f);
    EXPECT_NE(p, nullptr);
    EXPECT_TRUE(registry.has<Position>(e1));

    p = registry.get<Position>(e1);
    ASSERT_NE(p, nullptr);
    EXPECT_FLOAT_EQ(p->x, 1.0f);
    EXPECT_FLOAT_EQ(p->y, -1.0f);

    registry.remove<Position>(e1);
    EXPECT_FALSE(registry.has<Position>(e1));
    EXPECT_EQ(registry.get<Position>(e1), nullptr);

    registry.remove<Position>(e1);
}

TEST_F(ComponentRegistryTest, RemoveEntity_Always_RemovesEveryComponent) {
    Component::Registry registry;
    ASSERT_NE(registry.emplace<Position>(e1, 1.0f, 2.0f), nullptr);
    ASSERT_NE(registry.emplace<Velocity>(e1, 3.0f, 4.0f), nullptr);
    ASSERT_NE(registry.emplace<Position>(e2, 5.0f, 6.0f), nullptr);

    registry.removeEntity(e1);

    EXPECT_FALSE(registry.has<Position>(e1));
    EXPECT_FALSE(registry.has<Velocity>(e1));
    EXPECT_EQ(registry.getPool<Position>()->getData().second, 1);
    EXPECT_EQ(registry.getPool<Velocity>()->getData().second, 0);
    ASSERT_NE(registry.get<Position>(e2), nullptr);
    EXPECT_FLOAT_EQ(registry.get<Position>(e2)->x, 5.0f);

    registry.removeEntity(e1);
}

TEST_F(ComponentRegistryTest, GetSize_Always_OK) {
    Component::Registry registry;

    EXPECT_EQ(registry.getSize(), 0);

    EXPECT_TRUE(registry.submit<Position>());
    EXPECT_EQ(registry.getSize(), 1);

    EXPECT_TRUE(registry.submit<Velocity>());
    EXPECT_EQ(registry.getSize(), 2);

    EXPECT_FALSE(registry.submit<Position>());
    EXPECT_EQ(registry.getSize(), 2);
}

TEST_F(ComponentRegistryTest, Revoke_InBounds_RemovesStorageAndArchetypes) {
    Component::Registry registry;

    EXPECT_TRUE(registry.submit<Position>());
    const Component::ID id = registry.getID<Position>();
    [[maybe_unused]] Position* position = registry.emplace<Position>(e1, 1.0f, 2.0f);
    EXPECT_TRUE(registry.has<Position>(e1));

    EXPECT_TRUE(registry.revoke<Position>());

    EXPECT_EQ(registry.getSize(), 0);
    EXPECT_TRUE(registry.getName(id).empty());
    EXPECT_EQ(registry.getPool<Position>(), nullptr);
    EXPECT_FALSE(registry.has<Position>(e1));
}

TEST_F(ComponentRegistryTest, Revoke_Missing_ReturnsFalse) {
    Component::Registry registry;

    EXPECT_FALSE(registry.revoke<Position>());
}
