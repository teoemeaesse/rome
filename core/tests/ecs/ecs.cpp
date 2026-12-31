#include "rm/ecs/ecs.hpp"

#include <gtest/gtest.h>

#include "ecs/support.hpp"
#include "rm/ecs/system/view.hpp"

using namespace rome;
using namespace rome::core;

namespace {
    struct Resource {
        std::shared_ptr<i32> handle;

        RM_REFLECT;
    };
}  // namespace
RM_REFLECT_IMPL(Resource, "Resource");

TEST(ECS, RunSystem_GroupView_MatchesGroup) {
    ECS ecs;
    u32 iterations = 0;

    ASSERT_TRUE(ecs.submitSystem(ecs.createSystem("movement")
                                     .reads<Velocity>()
                                     .writes<Position>()
                                     .requireFull()
                                     .build([&](System::Context& ctx) {
                                         System::View<Position, Velocity> view(ctx);
                                         for (auto&& [position, velocity] : view) {
                                             position.x += velocity.dx;
                                             position.y += velocity.dy;
                                             iterations++;
                                         }
                                     })));
    const System::ID id = ecs.getSystemID("movement");

    Entity moving = ecs.createEntity();
    ecs.addComponent<Position>(moving, 1.0f, 2.0f);
    ecs.addComponent<Velocity>(moving, 3.0f, 4.0f);

    Entity stationary = ecs.createEntity();
    ecs.addComponent<Position>(stationary, 10.0f, 20.0f);

    ecs.runSystem(id);

    EXPECT_EQ(iterations, 1);
    ASSERT_NE(ecs.getComponent<Position>(moving), nullptr);
    EXPECT_FLOAT_EQ(ecs.getComponent<Position>(moving)->x, 4.0f);
    EXPECT_FLOAT_EQ(ecs.getComponent<Position>(moving)->y, 6.0f);
    ASSERT_NE(ecs.getComponent<Position>(stationary), nullptr);
    EXPECT_FLOAT_EQ(ecs.getComponent<Position>(stationary)->x, 10.0f);
    EXPECT_FLOAT_EQ(ecs.getComponent<Position>(stationary)->y, 20.0f);
}

TEST(ECS, SubmitSystem_ExistingEntity_MatchesGroup) {
    ECS ecs;
    u32 iterations = 0;

    Entity entity = ecs.createEntity();
    ecs.addComponent<Position>(entity, 1.0f, 2.0f);
    ecs.addComponent<Velocity>(entity, 3.0f, 4.0f);

    ASSERT_TRUE(ecs.submitSystem(ecs.createSystem("movement")
                                     .reads<Velocity>()
                                     .writes<Position>()
                                     .requireFull()
                                     .build([&](System::Context& ctx) {
                                         System::View<Position, Velocity> view(ctx);
                                         for (auto&& [position, velocity] : view) {
                                             position.x += velocity.dx;
                                             position.y += velocity.dy;
                                             iterations++;
                                         }
                                     })));
    const System::ID id = ecs.getSystemID("movement");

    ecs.runSystem(id);

    EXPECT_EQ(iterations, 1);
    ASSERT_NE(ecs.getComponent<Position>(entity), nullptr);
    EXPECT_FLOAT_EQ(ecs.getComponent<Position>(entity)->x, 4.0f);
    EXPECT_FLOAT_EQ(ecs.getComponent<Position>(entity)->y, 6.0f);
}

TEST(ECS, DestroyEntity_WithComponents_DestroysThem) {
    ECS ecs;
    u32 iterations = 0;
    ASSERT_TRUE(
        ecs.submitSystem(ecs.createSystem("count").reads<Resource>().requireFull().build([&](System::Context& ctx) {
            System::View<const Resource> view(ctx);
            for ([[maybe_unused]] auto&& components : view) iterations++;
        })));
    auto handle = std::make_shared<i32>(1);
    Entity destroyed = ecs.createEntity();
    ecs.addComponent<Resource>(destroyed, handle);
    Entity kept = ecs.createEntity();
    ecs.addComponent<Resource>(kept, handle);
    ASSERT_EQ(handle.use_count(), 3);

    ecs.destroyEntity(destroyed);
    EXPECT_EQ(handle.use_count(), 2);

    ecs.runSystems();
    EXPECT_EQ(iterations, 1);

    ecs.destroyEntity(destroyed);
    EXPECT_EQ(handle.use_count(), 2);
}

TEST(ECS, IsAlive_ReusedIndex_ReturnsFalse) {
    ECS ecs;
    Entity destroyed = ecs.createEntity();
    ecs.destroyEntity(destroyed);
    Entity reused = ecs.createEntity();
    ASSERT_EQ(destroyed.getIndex(), reused.getIndex());

    EXPECT_FALSE(ecs.isAlive(destroyed));
    EXPECT_TRUE(ecs.isAlive(reused));
}

TEST(ECS, GetComponent_ReusedIndex_ReturnsNullptr) {
    ECS ecs;
    Entity destroyed = ecs.createEntity();
    ecs.destroyEntity(destroyed);
    Entity reused = ecs.createEntity();
    ASSERT_EQ(destroyed.getIndex(), reused.getIndex());
    ecs.addComponent<Position>(reused, 1.0f, 2.0f);

    EXPECT_EQ(ecs.getComponent<Position>(destroyed), nullptr);
    ASSERT_NE(ecs.getComponent<Position>(reused), nullptr);
    EXPECT_FLOAT_EQ(ecs.getComponent<Position>(reused)->x, 1.0f);
}

TEST(ECS, GetComponent_Missing_ReturnsNullptr) {
    ECS ecs;
    Entity entity = ecs.createEntity();
    ecs.submitComponent<Position>();

    EXPECT_EQ(ecs.getComponent<Position>(entity), nullptr);
}

TEST(ECS, AddComponent_ReusedIndex_ReturnsNullptr) {
    ECS ecs;
    Entity destroyed = ecs.createEntity();
    ecs.destroyEntity(destroyed);
    Entity reused = ecs.createEntity();
    ASSERT_EQ(destroyed.getIndex(), reused.getIndex());

    EXPECT_EQ(ecs.addComponent<Position>(destroyed, 1.0f, 2.0f), nullptr);
    EXPECT_EQ(ecs.getComponent<Position>(reused), nullptr);
}

TEST(ECS, RemoveComponent_ReusedIndex_KeepsComponent) {
    ECS ecs;
    Entity destroyed = ecs.createEntity();
    ecs.destroyEntity(destroyed);
    Entity reused = ecs.createEntity();
    ASSERT_EQ(destroyed.getIndex(), reused.getIndex());
    ecs.addComponent<Position>(reused, 1.0f, 2.0f);

    ecs.removeComponent<Position>(destroyed);

    EXPECT_NE(ecs.getComponent<Position>(reused), nullptr);
}

TEST(ECS, DestroyEntity_OutsideGroup_OK) {
    ECS ecs;
    ASSERT_TRUE(
        ecs.submitSystem(ecs.createSystem("movement").writes<Position>().requireFull().build([](System::Context&) {})));
    Entity entity = ecs.createEntity();
    ecs.addComponent<Velocity>(entity, 1.0f, 2.0f);

    ecs.destroyEntity(entity);

    EXPECT_NE(ecs.createEntity(), entity);
}

TEST(ECS, Check_SubmitRevokeDeclarations_OK) {
    ECS ecs;

    EXPECT_FALSE(ecs.checkComponent<Position>());
    ecs.submitComponent<Position>();
    EXPECT_TRUE(ecs.checkComponent<Position>());
    EXPECT_TRUE(ecs.checkComponent("Position"));
    EXPECT_EQ(ecs.getComponentID("Position"), ecs.getComponentID<Position>());
    EXPECT_EQ(ecs.getComponentName<Position>(), "Position");
    EXPECT_EQ(ecs.getComponentName(ecs.getComponentID<Position>()), "Position");
    EXPECT_TRUE(ecs.revokeComponent("Position"));
    EXPECT_FALSE(ecs.checkComponent<Position>());

    EXPECT_TRUE(
        ecs.submitSystem(ecs.createSystem("movement").writes<Velocity>().requireFull().build([](System::Context&) {})));
    System::ID system = ecs.getSystemID("movement");
    ASSERT_NE(system, System::INVALID_ID);
    EXPECT_TRUE(ecs.checkSystem(system));
    EXPECT_TRUE(ecs.checkSystem("movement"));
    EXPECT_TRUE(ecs.revokeSystem("movement"));
    EXPECT_FALSE(ecs.checkSystem(system));
}
