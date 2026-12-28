#include <gtest/gtest.h>

#include "ecs/support.hpp"
#include "rm/ecs/event/bus.hpp"
#include "rm/ecs/event/registry.hpp"

using namespace rome;
using namespace rome::core;

namespace {
    struct TestEvent {
        i32 value;

        RM_REFLECT;
    };
}  // namespace
RM_REFLECT_IMPL(TestEvent, "TestEvent", Fields().with<&Self::value>("value"));

using EventBusTest = WorldTest;

TEST(EventRegistry, Submit_DuplicateEvent_OK) {
    Event::Registry registry;

    EXPECT_TRUE(registry.submit("TestEvent"));
    Event::ID id0 = registry.getID("TestEvent");
    EXPECT_FALSE(registry.submit("TestEvent"));
    Event::ID id1 = registry.getID("TestEvent");

    EXPECT_NE(id0, Event::INVALID_ID);
    EXPECT_EQ(id0, id1);
    EXPECT_TRUE(registry.check("TestEvent"));
}

TEST(EventRegistry, Submit_DifferentEvents_DifferentIDs) {
    Event::Registry registry;

    EXPECT_TRUE(registry.submit("TestEvent"));
    EXPECT_TRUE(registry.submit("OtherTestEvent"));
    Event::ID first = registry.getID("TestEvent");
    Event::ID second = registry.getID("OtherTestEvent");

    EXPECT_NE(first, Event::INVALID_ID);
    EXPECT_NE(second, Event::INVALID_ID);
    EXPECT_NE(first, second);
}

TEST(EventRegistry, Get_OutOfBounds_ReturnsNullID) {
    Event::Registry registry;

    EXPECT_EQ(registry.getID("MissingEvent"), Event::INVALID_ID);
}

TEST(EventRegistry, Revoke_SubmittedEvent_OK) {
    Event::Registry registry;

    EXPECT_TRUE(registry.submit("TestEvent"));
    Event::ID id = registry.getID("TestEvent");
    ASSERT_NE(id, Event::INVALID_ID);
    EXPECT_TRUE(registry.check("TestEvent"));

    EXPECT_TRUE(registry.revoke("TestEvent"));
    EXPECT_FALSE(registry.check("TestEvent"));
    EXPECT_EQ(registry.getID("TestEvent"), Event::INVALID_ID);
    EXPECT_FALSE(registry.revoke("TestEvent"));
}

TEST(EventStorage, PushSwapRead_Always_OK) {
    Event::Storage<TestEvent> storage;

    EXPECT_TRUE(storage.empty());

    storage.push(TestEvent{1});
    EXPECT_FALSE(storage.empty());
    EXPECT_TRUE(storage.read().empty());

    storage.swap();

    ASSERT_EQ(storage.read().size(), 1);
    EXPECT_EQ(storage.read()[0].value, 1);

    storage.emplace(2);
    storage.swap();

    ASSERT_EQ(storage.read().size(), 1);
    EXPECT_EQ(storage.read()[0].value, 2);
}

TEST_F(EventBusTest, Queue_Always_OK) {
    events.submit(Reflect::getName<TestEvent>());
    Event::Bus bus(world);

    bus.enter<TestEvent>();

    bus.queue<TestEvent>().push(TestEvent{42});
    EXPECT_TRUE(bus.queue<TestEvent>().read().empty());

    bus.swap();

    ASSERT_EQ(bus.queue<TestEvent>().read().size(), 1);
    EXPECT_EQ(bus.queue<TestEvent>().read()[0].value, 42);
}

TEST_F(EventBusTest, Submit_Duplicate_Throws) {
    events.submit(Reflect::getName<TestEvent>());
    Event::Bus bus(world);

    bus.enter<TestEvent>();

    EXPECT_THROW(bus.enter<TestEvent>(), Exception);
}

TEST_F(EventBusTest, Queue_MissingQueue_Throws) {
    events.submit(Reflect::getName<TestEvent>());
    Event::Bus bus(world);

    EXPECT_THROW(bus.queue<TestEvent>(), Exception);
}
