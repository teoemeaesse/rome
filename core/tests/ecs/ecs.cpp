#include "rm/ecs/ecs.hpp"

#include <gtest/gtest.h>

#include "ecs/support.hpp"
#include "rm/ecs/system/view.hpp"

using namespace rome;
using namespace rome::core;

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
    EXPECT_FLOAT_EQ(ecs.getComponent<Position>(moving).x, 4.0f);
    EXPECT_FLOAT_EQ(ecs.getComponent<Position>(moving).y, 6.0f);
    EXPECT_FLOAT_EQ(ecs.getComponent<Position>(stationary).x, 10.0f);
    EXPECT_FLOAT_EQ(ecs.getComponent<Position>(stationary).y, 20.0f);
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
    EXPECT_FLOAT_EQ(ecs.getComponent<Position>(entity).x, 4.0f);
    EXPECT_FLOAT_EQ(ecs.getComponent<Position>(entity).y, 6.0f);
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
