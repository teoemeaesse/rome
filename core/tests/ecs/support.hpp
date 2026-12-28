#pragma once

#include <gtest/gtest.h>

#include "rm/ecs/component/registry.hpp"
#include "rm/ecs/entity/registry.hpp"
#include "rm/ecs/event/registry.hpp"
#include "rm/ecs/system/registry.hpp"
#include "rm/ecs/world.hpp"
#include "rm/reflection/external/primitives.hpp"
#include "rm/reflection/traits/field.hpp"

struct Position {
    rome::f32 x, y;

    RM_REFLECT;
};
RM_REFLECT_IMPL(Position, "Position", Fields().with<&Self::x>("x").with<&Self::y>("y"));

struct Velocity {
    rome::f32 dx, dy;

    RM_REFLECT;
};
RM_REFLECT_IMPL(Velocity, "Velocity", Fields().with<&Self::dx>("dx").with<&Self::dy>("dy"));

/**
 * @brief An empty world and its registries.
 */
class WorldTest : public ::testing::Test {
    protected:
    rome::core::System::Registry systems;
    rome::core::Component::Registry components;
    rome::core::Entity::Registry entities;
    rome::core::Event::Registry events;
    rome::core::World world{systems, components, entities, events};
};
