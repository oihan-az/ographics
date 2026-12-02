#include <gtest/gtest.h>

#include <omega/core/component/component_event.hpp>
#include <omega/core/component/component_system.hpp>
#include <omega/core/entity/entity_event.hpp>
#include <omega/core/entity/entity_system.hpp>
#include <omega/core/event/event_system.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <random>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using namespace omega;

struct Position
{
    float x = 0.0f;
    float y = 0.0f;
    bool operator==(const Position&) const = default;
};

struct Velocity
{
    float x = 0.0f;
    float y = 0.0f;
    bool operator==(const Velocity&) const = default;
};

struct Health
{
    int value = 100;
    bool operator==(const Health&) const = default;
};

struct DependentComponent
{
};
struct LeafComponent
{
};

namespace omega
{
template <> struct ComponentTraits<DependentComponent>
{
    using Dependencies = TypeList<Position>;
};

template <> struct ComponentTraits<LeafComponent>
{
    using Dependencies = TypeList<DependentComponent>;
};
} // namespace omega

class ComponentSystemTest : public ::testing::Test
{
  protected:
    EventSystem events;
    EntitySystem entities{events};
    ComponentSystem components{events, entities};

    void update()
    {
        events.swap_all_buffers();
        entities.update();
        components.update();
    }

    Entity create_alive_entity()
    {
        Entity entity = entities.create_entity();
        update();
        return entity;
    }

    template <typename T> void expect_component(Entity entity)
    {
        EXPECT_TRUE(components.has<T>(entity));
        EXPECT_NE(components.get<T>(entity), nullptr);
    }

    template <typename T> void expect_no_component(Entity entity)
    {
        EXPECT_FALSE(components.has<T>(entity));
        EXPECT_EQ(components.get<T>(entity), nullptr);
    }

    template <typename T> const auto& component_events()
    {
        return events.get_queue<ComponentEvent<T>>().get_events();
    }

    template <typename T> void expect_event(ComponentEventType type, Entity entity)
    {
        const auto& queue = component_events<T>();
        ASSERT_EQ(queue.size(), 1u);
        EXPECT_EQ(queue.front().type, type);
        EXPECT_EQ(queue.front().entity, entity);
    }
};

// ============================================================
// ADDITION AND PENDING ACCESS
// ============================================================

TEST_F(ComponentSystemTest, Add_IsDeferredUntilUpdate)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(components.add<Position>(entity, Position{10, 20}));
    expect_no_component<Position>(entity);
    EXPECT_TRUE(components.has_requested<Position>(entity));
    EXPECT_EQ(components.get_storage<Position>().size(), 0u);
    EXPECT_TRUE(components.entities_with<Position>().empty());
    EXPECT_TRUE(component_events<Position>().empty());
    update();
    expect_component<Position>(entity);
    ASSERT_NE(components.get<Position>(entity), nullptr);
    EXPECT_EQ(*components.get<Position>(entity), (Position{10, 20}));
    EXPECT_EQ(components.get_pending<Position>(entity), nullptr);
    EXPECT_TRUE(components.has_requested<Position>(entity));
    expect_event<Position>(ComponentEventType::Added, entity);
}

TEST_F(ComponentSystemTest, Add_PendingComponentCanBeEditedBeforeUpdate)
{
    Entity entity = entities.create_entity();
    ASSERT_TRUE(components.add<Position>(entity, Position{5, 8}));
    Position* pending = components.get_pending<Position>(entity);
    ASSERT_NE(pending, nullptr);
    pending->x = 42;
    pending->y = 81;
    const ComponentSystem& read_only = components;
    ASSERT_NE(read_only.get_pending<Position>(entity), nullptr);
    EXPECT_EQ(*read_only.get_pending<Position>(entity), (Position{42, 81}));
    EXPECT_EQ(read_only.get<Position>(entity), nullptr);
    EXPECT_FALSE(components.mark_dirty<Position>(entity));
    update();
    ASSERT_TRUE(entities.is_alive(entity));
    ASSERT_NE(components.get<Position>(entity), nullptr);
    EXPECT_EQ(*components.get<Position>(entity), (Position{42, 81}));
    expect_event<Position>(ComponentEventType::Added, entity);
}

TEST_F(ComponentSystemTest, Add_RejectsInvalidEntity)
{
    EXPECT_FALSE(components.add<Position>(Entity::invalid(), Position{}));
    EXPECT_FALSE(components.has_storage<Position>());
}

TEST_F(ComponentSystemTest, Add_RejectsDeadEntity)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(entities.destroy_entity(entity));
    EXPECT_FALSE(components.add<Position>(entity, Position{}));
    update();
    EXPECT_FALSE(components.add<Position>(entity, Position{}));
}

TEST_F(ComponentSystemTest, Add_RejectsDuplicatePendingAndCommittedComponent)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(components.add<Position>(entity, Position{1, 2}));
    EXPECT_FALSE(components.add<Position>(entity, Position{3, 4}));
    ASSERT_NE(components.get_pending<Position>(entity), nullptr);
    EXPECT_EQ(*components.get_pending<Position>(entity), (Position{1, 2}));
    update();
    EXPECT_FALSE(components.add<Position>(entity, Position{5, 6}));
    ASSERT_NE(components.get<Position>(entity), nullptr);
    EXPECT_EQ(*components.get<Position>(entity), (Position{1, 2}));
    update();
    EXPECT_TRUE(component_events<Position>().empty());
}

TEST_F(ComponentSystemTest, Add_AllowsDifferentComponentTypes)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(components.add<Position>(entity, Position{1, 2}));
    ASSERT_TRUE(components.add<Velocity>(entity, Velocity{3, 4}));
    ASSERT_TRUE(components.add<Health>(entity, Health{75}));
    update();
    expect_component<Position>(entity);
    expect_component<Velocity>(entity);
    expect_component<Health>(entity);
}

TEST_F(ComponentSystemTest, Add_AllowsSameComponentTypeOnDifferentEntities)
{
    Entity first = create_alive_entity();
    Entity second = create_alive_entity();
    ASSERT_TRUE(components.add<Position>(first, Position{1, 2}));
    ASSERT_TRUE(components.add<Position>(second, Position{3, 4}));
    EXPECT_EQ(components.get_storage<Position>().size(), 0u);
    update();
    EXPECT_EQ(components.get_storage<Position>().size(), 2u);
    expect_component<Position>(first);
    expect_component<Position>(second);
}

// ============================================================
// REMOVAL AND COALESCING
// ============================================================

TEST_F(ComponentSystemTest, Remove_IsDeferredUntilUpdate)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(components.add<Position>(entity, Position{1, 2}));
    update();
    ASSERT_TRUE(components.remove<Position>(entity));
    expect_component<Position>(entity);
    EXPECT_FALSE(components.has_requested<Position>(entity));
    EXPECT_EQ(components.get_pending<Position>(entity), nullptr);
    EXPECT_EQ(components.get_storage<Position>().size(), 1u);
    EXPECT_FALSE(components.remove<Position>(entity));
    update();
    expect_no_component<Position>(entity);
    expect_event<Position>(ComponentEventType::Removed, entity);
    update();
    EXPECT_TRUE(component_events<Position>().empty());
}

TEST_F(ComponentSystemTest, Remove_CancelsPendingAddition)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(components.add<Position>(entity, Position{}));
    ASSERT_TRUE(components.remove<Position>(entity));
    EXPECT_FALSE(components.has_requested<Position>(entity));
    EXPECT_EQ(components.get_pending<Position>(entity), nullptr);
    update();
    expect_no_component<Position>(entity);
    EXPECT_TRUE(component_events<Position>().empty());
}

TEST_F(ComponentSystemTest, Remove_ReturnsFalseWhenStorageDoesNotExist)
{
    Entity entity = create_alive_entity();
    EXPECT_FALSE(components.remove<Position>(entity));
}

TEST_F(ComponentSystemTest, Remove_ReturnsFalseWhenComponentDoesNotExist)
{
    Entity entity = create_alive_entity();
    components.get_storage<Position>();
    EXPECT_FALSE(components.remove<Position>(entity));
    update();
    EXPECT_TRUE(component_events<Position>().empty());
}

TEST_F(ComponentSystemTest, Remove_DoesNotAffectOtherComponentTypes)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(components.add<Position>(entity, Position{}));
    ASSERT_TRUE(components.add<Velocity>(entity, Velocity{}));
    update();
    ASSERT_TRUE(components.remove<Position>(entity));
    update();
    expect_no_component<Position>(entity);
    expect_component<Velocity>(entity);
}

TEST_F(ComponentSystemTest, Remove_DoesNotAffectOtherEntities)
{
    Entity first = create_alive_entity();
    Entity second = create_alive_entity();
    ASSERT_TRUE(components.add<Position>(first, Position{1, 2}));
    ASSERT_TRUE(components.add<Position>(second, Position{3, 4}));
    update();
    ASSERT_TRUE(components.remove<Position>(first));
    update();
    expect_no_component<Position>(first);
    ASSERT_NE(components.get<Position>(second), nullptr);
    EXPECT_EQ(*components.get<Position>(second), (Position{3, 4}));
}

TEST_F(ComponentSystemTest, Remove_CanBeCalledOnEntityPendingDestruction)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(components.add<Position>(entity, Position{}));
    update();
    ASSERT_TRUE(entities.destroy_entity(entity));
    EXPECT_TRUE(components.remove<Position>(entity));
    expect_component<Position>(entity);
    update();
    expect_no_component<Position>(entity);
    expect_event<Position>(ComponentEventType::Removed, entity);
}

TEST_F(ComponentSystemTest, Events_AddRemoveAddPublishesOnlyFinalAddition)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(components.add<Position>(entity, Position{1, 2}));
    ASSERT_TRUE(components.remove<Position>(entity));
    ASSERT_TRUE(components.add<Position>(entity, Position{3, 4}));
    update();
    ASSERT_NE(components.get<Position>(entity), nullptr);
    EXPECT_EQ(*components.get<Position>(entity), (Position{3, 4}));
    expect_event<Position>(ComponentEventType::Added, entity);
}

TEST_F(ComponentSystemTest, Events_RemoveAddReplacesCommittedComponent)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(components.add<Position>(entity, Position{1, 2}));
    update();
    ASSERT_TRUE(components.remove<Position>(entity));
    ASSERT_TRUE(components.add<Position>(entity, Position{3, 4}));
    ASSERT_NE(components.get<Position>(entity), nullptr);
    ASSERT_NE(components.get_pending<Position>(entity), nullptr);
    EXPECT_EQ(*components.get<Position>(entity), (Position{1, 2}));
    EXPECT_EQ(*components.get_pending<Position>(entity), (Position{3, 4}));
    update();
    ASSERT_NE(components.get<Position>(entity), nullptr);
    EXPECT_EQ(*components.get<Position>(entity), (Position{3, 4}));
    const auto& queue = component_events<Position>();
    ASSERT_EQ(queue.size(), 2u);
    EXPECT_EQ(queue[0].type, ComponentEventType::Removed);
    EXPECT_EQ(queue[1].type, ComponentEventType::Added);
    EXPECT_EQ(queue[0].entity, entity);
    EXPECT_EQ(queue[1].entity, entity);
    EXPECT_EQ(components.get_storage<Position>().size(), 1u);
}

TEST_F(ComponentSystemTest, Events_RemoveAddRemovePublishesOnlyRemoval)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(components.add<Position>(entity, Position{}));
    update();
    ASSERT_TRUE(components.remove<Position>(entity));
    ASSERT_TRUE(components.add<Position>(entity, Position{3, 4}));
    ASSERT_TRUE(components.remove<Position>(entity));
    update();
    expect_no_component<Position>(entity);
    expect_event<Position>(ComponentEventType::Removed, entity);
}

// ============================================================
// ACCESS AND STORAGE MANAGEMENT
// ============================================================

TEST_F(ComponentSystemTest, Accessors_GetAndConstGetReturnCommittedComponent)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(components.add<Position>(entity, Position{12, 24}));
    const ComponentSystem& read_only = components;
    EXPECT_EQ(components.get<Position>(entity), nullptr);
    EXPECT_EQ(read_only.get<Position>(entity), nullptr);
    update();
    ASSERT_NE(components.get<Position>(entity), nullptr);
    ASSERT_NE(read_only.get<Position>(entity), nullptr);
    EXPECT_EQ(*components.get<Position>(entity), (Position{12, 24}));
    EXPECT_EQ(*read_only.get<Position>(entity), (Position{12, 24}));
}

TEST_F(ComponentSystemTest, Accessors_GetReturnsNullForMissingComponent)
{
    Entity entity = create_alive_entity();
    const ComponentSystem& read_only = components;
    EXPECT_EQ(components.get<Position>(entity), nullptr);
    EXPECT_EQ(read_only.get<Position>(entity), nullptr);
    EXPECT_EQ(components.get_pending<Position>(entity), nullptr);
    EXPECT_EQ(read_only.get_pending<Position>(entity), nullptr);
    EXPECT_FALSE(components.has_requested<Position>(entity));
}

TEST_F(ComponentSystemTest, Accessors_HasStorage)
{
    EXPECT_FALSE(components.has_storage<Position>());
    components.get_storage<Position>();
    EXPECT_TRUE(components.has_storage<Position>());
}

TEST_F(ComponentSystemTest, Accessors_GetStorageReturnsSameStorage)
{
    auto& first = components.get_storage<Position>();
    auto& second = components.get_storage<Position>();
    EXPECT_EQ(&first, &second);
}

TEST_F(ComponentSystemTest, Storage_RemoveEmptyStorage)
{
    components.get_storage<Position>();
    ASSERT_TRUE(components.remove_storage<Position>());
    EXPECT_FALSE(components.has_storage<Position>());
    EXPECT_FALSE(components.remove_storage<Position>());
}

TEST_F(ComponentSystemTest, Storage_RemoveRejectsPendingOrCommittedComponents)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(components.add<Position>(entity, Position{}));
    EXPECT_FALSE(components.remove_storage<Position>());
    update();
    EXPECT_FALSE(components.remove_storage<Position>());
    ASSERT_TRUE(components.remove<Position>(entity));
    EXPECT_FALSE(components.remove_storage<Position>());
    update();
    EXPECT_TRUE(components.remove_storage<Position>());
}

TEST_F(ComponentSystemTest, Storage_RemoveStorageDoesNotAffectOtherStorages)
{
    Entity entity = create_alive_entity();
    components.get_storage<Position>();
    ASSERT_TRUE(components.add<Velocity>(entity, Velocity{3, 4}));
    update();
    ASSERT_TRUE(components.remove_storage<Position>());
    expect_component<Velocity>(entity);
}

TEST_F(ComponentSystemTest, Storage_SizeAndDenseIndicesTrackCommittedComponents)
{
    Entity first = entities.create_entity();
    Entity second = entities.create_entity();
    Entity third = entities.create_entity();
    auto& storage = components.get_storage<Position>();
    ASSERT_TRUE(components.add<Position>(first, Position{1, 2}));
    ASSERT_TRUE(components.add<Position>(second, Position{3, 4}));
    ASSERT_TRUE(components.add<Position>(third, Position{5, 6}));
    EXPECT_EQ(storage.size(), 0u);
    update();
    ASSERT_EQ(storage.size(), 3u);
    for (Entity entity : {first, second, third})
    {
        ASSERT_LT(storage.get_index(entity), storage.size());
        EXPECT_EQ(storage.entity_at(storage.get_index(entity)), entity);
    }
    const uint32_t removed_index = storage.get_index(second);
    const uint32_t last_index = storage.size() - 1;
    const Entity last = storage.entity_at(last_index);
    ASSERT_TRUE(components.remove<Position>(second));
    EXPECT_EQ(storage.size(), 3u);
    update();
    ASSERT_EQ(storage.size(), 2u);
    expect_no_component<Position>(second);
    const auto& queue = component_events<Position>();
    ASSERT_EQ(queue.size(), 1u);
    EXPECT_EQ(queue[0].type, ComponentEventType::Removed);
    EXPECT_EQ(queue[0].entity, second);
    EXPECT_EQ(queue[0].swap_info.exchanged, removed_index != last_index);
    if (removed_index != last_index)
    {
        EXPECT_EQ(queue[0].swap_info.old_index, last_index);
        EXPECT_EQ(queue[0].swap_info.new_index, removed_index);
        EXPECT_EQ(storage.entity_at(removed_index), last);
    }
    for (Entity entity : {first, third})
    {
        ASSERT_LT(storage.get_index(entity), storage.size());
        EXPECT_EQ(storage.entity_at(storage.get_index(entity)), entity);
    }
}

// ============================================================
// MODIFICATION AND EVENT DELIVERY
// ============================================================

TEST_F(ComponentSystemTest, MarkDirty_PublishesModifiedEvent)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(components.add<Position>(entity, Position{}));
    update();
    ASSERT_TRUE(components.mark_dirty<Position>(entity));
    update();
    expect_event<Position>(ComponentEventType::Modified, entity);
    update();
    EXPECT_TRUE(component_events<Position>().empty());
}

TEST_F(ComponentSystemTest, MarkDirty_ReturnsFalseForMissingComponent)
{
    Entity entity = create_alive_entity();
    EXPECT_FALSE(components.mark_dirty<Position>(entity));
}

TEST_F(ComponentSystemTest, MarkDirty_ReturnsFalseForDeadEntity)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(components.add<Position>(entity, Position{}));
    update();
    ASSERT_TRUE(entities.destroy_entity(entity));
    EXPECT_FALSE(components.mark_dirty<Position>(entity));
}

TEST_F(ComponentSystemTest, MarkDirty_DoesNotModifyComponent)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(components.add<Position>(entity, Position{10, 20}));
    update();
    ASSERT_TRUE(components.mark_dirty<Position>(entity, ComponentModifiedOrigin::Propagated));
    ASSERT_NE(components.get<Position>(entity), nullptr);
    EXPECT_EQ(*components.get<Position>(entity), (Position{10, 20}));
    update();
    expect_event<Position>(ComponentEventType::Modified, entity);
    ASSERT_EQ(component_events<Position>().size(), 1u);
    EXPECT_EQ(component_events<Position>()[0].origin, ComponentModifiedOrigin::Propagated);
}

TEST_F(ComponentSystemTest, Events_AddAndRemovePublishInCommitFrameOnly)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(components.add<Position>(entity, Position{}));
    EXPECT_TRUE(component_events<Position>().empty());
    events.swap_all_buffers();
    EXPECT_TRUE(component_events<Position>().empty());
    entities.update();
    components.update();
    expect_event<Position>(ComponentEventType::Added, entity);
    update();
    EXPECT_TRUE(component_events<Position>().empty());
    ASSERT_TRUE(components.remove<Position>(entity));
    EXPECT_TRUE(component_events<Position>().empty());
    events.swap_all_buffers();
    EXPECT_TRUE(component_events<Position>().empty());
    entities.update();
    components.update();
    expect_event<Position>(ComponentEventType::Removed, entity);
    update();
    EXPECT_TRUE(component_events<Position>().empty());
}

TEST_F(ComponentSystemTest, Events_RequestsAfterSwapWaitForNextUpdate)
{
    Entity entity = create_alive_entity();
    events.swap_all_buffers();
    ASSERT_TRUE(components.add<Position>(entity, Position{}));
    entities.update();
    components.update();
    expect_no_component<Position>(entity);
    EXPECT_TRUE(component_events<Position>().empty());
    update();
    expect_component<Position>(entity);
    expect_event<Position>(ComponentEventType::Added, entity);
}

TEST_F(ComponentSystemTest, EventProcessing_NoEventsDoesNotChangeStorage)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(components.add<Position>(entity, Position{7, 9}));
    update();
    for (int i = 0; i < 10; ++i)
    {
        update();
        ASSERT_NE(components.get<Position>(entity), nullptr);
        EXPECT_EQ(*components.get<Position>(entity), (Position{7, 9}));
        EXPECT_TRUE(component_events<Position>().empty());
    }
}

TEST_F(ComponentSystemTest, EventProcessing_EntityRemovalRequiresBufferSwap)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(components.add<Position>(entity, Position{}));
    update();
    ASSERT_TRUE(entities.destroy_entity(entity));
    components.update();
    expect_component<Position>(entity);
    update();
    expect_no_component<Position>(entity);
}

// ============================================================
// ENTITY DESTRUCTION
// ============================================================

TEST_F(ComponentSystemTest, Destruction_RemovesAllCommittedComponents)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(components.add<Position>(entity, Position{}));
    ASSERT_TRUE(components.add<Velocity>(entity, Velocity{}));
    ASSERT_TRUE(components.add<Health>(entity, Health{}));
    update();
    ASSERT_TRUE(entities.destroy_entity(entity));
    expect_component<Position>(entity);
    expect_component<Velocity>(entity);
    expect_component<Health>(entity);
    update();
    expect_no_component<Position>(entity);
    expect_no_component<Velocity>(entity);
    expect_no_component<Health>(entity);
    expect_event<Position>(ComponentEventType::Removed, entity);
    expect_event<Velocity>(ComponentEventType::Removed, entity);
    expect_event<Health>(ComponentEventType::Removed, entity);
}

TEST_F(ComponentSystemTest, Destruction_CancelsPendingAdditions)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(components.add<Position>(entity, Position{}));
    ASSERT_TRUE(components.add<Velocity>(entity, Velocity{}));
    ASSERT_TRUE(entities.destroy_entity(entity));
    update();
    expect_no_component<Position>(entity);
    expect_no_component<Velocity>(entity);
    EXPECT_FALSE(components.has_requested<Position>(entity));
    EXPECT_FALSE(components.has_requested<Velocity>(entity));
    EXPECT_EQ(components.get_pending<Position>(entity), nullptr);
    EXPECT_TRUE(component_events<Position>().empty());
    EXPECT_TRUE(component_events<Velocity>().empty());
}

TEST_F(ComponentSystemTest, Destruction_CancelsCreationAndPendingComponents)
{
    Entity entity = entities.create_entity();
    ASSERT_TRUE(components.add<Position>(entity, Position{}));
    ASSERT_TRUE(entities.destroy_entity(entity));
    update();
    EXPECT_FALSE(entities.is_alive(entity));
    expect_no_component<Position>(entity);
    EXPECT_FALSE(components.has_requested<Position>(entity));
    EXPECT_TRUE(component_events<Position>().empty());
}

TEST_F(ComponentSystemTest, Destruction_CancelsPendingReplacement)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(components.add<Position>(entity, Position{1, 2}));
    update();
    ASSERT_TRUE(components.remove<Position>(entity));
    ASSERT_TRUE(components.add<Position>(entity, Position{3, 4}));
    ASSERT_TRUE(entities.destroy_entity(entity));
    update();
    expect_no_component<Position>(entity);
    EXPECT_FALSE(components.has_requested<Position>(entity));
    EXPECT_EQ(components.get_pending<Position>(entity), nullptr);
    expect_event<Position>(ComponentEventType::Removed, entity);
}

TEST_F(ComponentSystemTest, Destruction_MultipleEntitiesPreserveSurvivor)
{
    Entity first = entities.create_entity();
    Entity second = entities.create_entity();
    Entity third = entities.create_entity();
    ASSERT_TRUE(components.add<Position>(first, Position{1, 2}));
    ASSERT_TRUE(components.add<Position>(second, Position{3, 4}));
    ASSERT_TRUE(components.add<Position>(third, Position{5, 6}));
    update();
    ASSERT_TRUE(entities.destroy_entity(first));
    ASSERT_TRUE(entities.destroy_entity(second));
    update();
    expect_no_component<Position>(first);
    expect_no_component<Position>(second);
    ASSERT_NE(components.get<Position>(third), nullptr);
    EXPECT_EQ(*components.get<Position>(third), (Position{5, 6}));
    EXPECT_EQ(components.get_storage<Position>().size(), 1u);
    ASSERT_EQ(component_events<Position>().size(), 2u);
}

TEST_F(ComponentSystemTest, Destruction_EntityWithoutComponents)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(entities.destroy_entity(entity));
    EXPECT_NO_THROW(update());
}

TEST_F(ComponentSystemTest, Destruction_DoesNotRemoveReplacementEntityComponents)
{
    Entity original = create_alive_entity();
    ASSERT_TRUE(components.add<Position>(original, Position{1, 2}));
    update();
    ASSERT_TRUE(entities.destroy_entity(original));
    update();
    Entity replacement = entities.create_entity();
    ASSERT_EQ(replacement.index, original.index);
    ASSERT_NE(replacement.generation, original.generation);
    ASSERT_TRUE(components.add<Position>(replacement, Position{3, 4}));
    update();
    expect_no_component<Position>(original);
    EXPECT_FALSE(components.has_requested<Position>(original));
    ASSERT_NE(components.get<Position>(replacement), nullptr);
    EXPECT_EQ(*components.get<Position>(replacement), (Position{3, 4}));
}

// ============================================================
// DEPENDENCIES
// ============================================================

TEST_F(ComponentSystemTest, Dependencies_AddsTransitiveDependenciesAsPending)
{
    Entity entity = entities.create_entity();
    ASSERT_TRUE(components.add<LeafComponent>(entity, LeafComponent{}));
    EXPECT_FALSE(components.has<Position>(entity));
    EXPECT_FALSE(components.has<DependentComponent>(entity));
    EXPECT_FALSE(components.has<LeafComponent>(entity));
    EXPECT_TRUE(components.has_requested<Position>(entity));
    EXPECT_TRUE(components.has_requested<DependentComponent>(entity));
    EXPECT_TRUE(components.has_requested<LeafComponent>(entity));
    Position* pending = components.get_pending<Position>(entity);
    ASSERT_NE(pending, nullptr);
    pending->x = 9;
    update();
    expect_component<Position>(entity);
    expect_component<DependentComponent>(entity);
    expect_component<LeafComponent>(entity);
    EXPECT_EQ(components.get<Position>(entity)->x, 9);
    expect_event<Position>(ComponentEventType::Added, entity);
    expect_event<DependentComponent>(ComponentEventType::Added, entity);
    expect_event<LeafComponent>(ComponentEventType::Added, entity);
}

TEST_F(ComponentSystemTest, Dependencies_RemovalCascadesThroughCommittedComponents)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(components.add<LeafComponent>(entity, LeafComponent{}));
    update();
    ASSERT_TRUE(components.remove<Position>(entity));
    EXPECT_FALSE(components.has_requested<Position>(entity));
    EXPECT_FALSE(components.has_requested<DependentComponent>(entity));
    EXPECT_FALSE(components.has_requested<LeafComponent>(entity));
    expect_component<Position>(entity);
    expect_component<DependentComponent>(entity);
    expect_component<LeafComponent>(entity);
    update();
    expect_no_component<Position>(entity);
    expect_no_component<DependentComponent>(entity);
    expect_no_component<LeafComponent>(entity);
    expect_event<Position>(ComponentEventType::Removed, entity);
    expect_event<DependentComponent>(ComponentEventType::Removed, entity);
    expect_event<LeafComponent>(ComponentEventType::Removed, entity);
}

TEST_F(ComponentSystemTest, Dependencies_RemovalCancelsPendingDependents)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(components.add<LeafComponent>(entity, LeafComponent{}));
    ASSERT_TRUE(components.remove<Position>(entity));
    update();
    expect_no_component<Position>(entity);
    expect_no_component<DependentComponent>(entity);
    expect_no_component<LeafComponent>(entity);
    EXPECT_TRUE(component_events<Position>().empty());
    EXPECT_TRUE(component_events<DependentComponent>().empty());
    EXPECT_TRUE(component_events<LeafComponent>().empty());
}

TEST_F(ComponentSystemTest, Dependencies_SharedPendingDependencyIsNotDuplicated)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(components.add<Position>(entity, Position{4, 5}));
    ASSERT_TRUE(components.add<LeafComponent>(entity, LeafComponent{}));
    update();
    ASSERT_NE(components.get<Position>(entity), nullptr);
    EXPECT_EQ(*components.get<Position>(entity), (Position{4, 5}));
    expect_event<Position>(ComponentEventType::Added, entity);
}

TEST_F(ComponentSystemTest, Dependencies_MarkDirtyPropagatesToCommittedDependents)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(components.add<LeafComponent>(entity, LeafComponent{}));
    update();
    ASSERT_TRUE(components.mark_dirty<Position>(entity));
    update();
    expect_event<Position>(ComponentEventType::Modified, entity);
    expect_event<DependentComponent>(ComponentEventType::Modified, entity);
    expect_event<LeafComponent>(ComponentEventType::Modified, entity);
}

// A cancelled request must not target a newly recreated typed storage.
TEST_F(ComponentSystemTest, Storage_RecreationIgnoresStaleRequests)
{
    Entity entity = create_alive_entity();
    ASSERT_TRUE(components.add<Position>(entity, Position{1, 2}));
    ASSERT_TRUE(components.remove<Position>(entity));
    ASSERT_TRUE(components.remove_storage<Position>());
    // Move the old request to the readable queue, then issue a new request.
    events.swap_all_buffers();
    ASSERT_TRUE(components.add<Position>(entity, Position{3, 4}));
    entities.update();
    components.update();
    expect_no_component<Position>(entity);
    EXPECT_TRUE(component_events<Position>().empty());
    update();
    ASSERT_NE(components.get<Position>(entity), nullptr);
    EXPECT_EQ(*components.get<Position>(entity), (Position{3, 4}));
    expect_event<Position>(ComponentEventType::Added, entity);
}

// ============================================================
// STRESS TEST REFERENCE MODEL
// ============================================================

// The reference tracks membership and values independently of sparse storage.
// A replacement is an addition to an entity that had a committed component
// at the beginning of the current batch, after a successful removal request.
// All test-side value edits use small exact integers (also for float fields).

template <typename T> struct ComponentReference
{
    using Map = std::unordered_map<Entity, T, EntityHash>;
    Map committed;
    Map requested;
    std::unordered_set<Entity, EntityHash> replacements;
    std::unordered_map<Entity, uint32_t, EntityHash> modifications;

    void add(ComponentSystem& components, Entity entity, T value)
    {
        const bool expected = !requested.contains(entity);
        ASSERT_EQ(components.add<T>(entity, value), expected);
        if (!expected)
            return;

        requested.emplace(entity, value);
        if (committed.contains(entity))
            replacements.insert(entity);
    }

    void remove(ComponentSystem& components, Entity entity)
    {
        const bool expected = requested.erase(entity) != 0;
        ASSERT_EQ(components.remove<T>(entity), expected);
        if (expected)
            replacements.erase(entity);
    }

    void destroy(Entity entity)
    {
        requested.erase(entity);
        replacements.erase(entity);
    }

    void edit(ComponentSystem& components, Entity entity, T value)
    {
        const bool pending =
            requested.contains(entity) && (!committed.contains(entity) || replacements.contains(entity));

        if (pending)
        {
            T* data = components.get_pending<T>(entity);
            ASSERT_NE(data, nullptr);
            *data = value;
            requested.at(entity) = value;
            return;
        }

        EXPECT_EQ(components.get_pending<T>(entity), nullptr);
        auto it = committed.find(entity);
        if (it == committed.end())
        {
            EXPECT_FALSE(components.mark_dirty<T>(entity));
            return;
        }

        T* data = components.get<T>(entity);
        ASSERT_NE(data, nullptr);
        *data = value;
        it->second = value;
        if (requested.contains(entity))
            requested.at(entity) = value;
        ASSERT_TRUE(components.mark_dirty<T>(entity));
        ++modifications[entity];
    }

    void validate_before_commit(ComponentSystem& components, const std::vector<Entity>& live_or_pending)
    {
        const auto& storage = components.get_storage<T>();
        ASSERT_EQ(storage.size(), committed.size());
        for (const auto& [entity, value] : committed)
        {
            ASSERT_NE(storage.get(entity), nullptr);
            EXPECT_EQ(*storage.get(entity), value);
            ASSERT_LT(storage.get_index(entity), storage.size());
            EXPECT_EQ(storage.entity_at(storage.get_index(entity)), entity);
        }
        for (Entity entity : live_or_pending)
        {
            EXPECT_EQ(components.has<T>(entity), committed.contains(entity));
            EXPECT_EQ(components.has_requested<T>(entity), requested.contains(entity));
            const bool pending =
                requested.contains(entity) && (!committed.contains(entity) || replacements.contains(entity));
            const T* data = components.get_pending<T>(entity);
            ASSERT_EQ(data != nullptr, pending);
            if (data)
                EXPECT_EQ(*data, requested.at(entity));
        }
    }

    void validate_after_commit(ComponentSystem& components, EntitySystem& entities, const std::vector<Entity>& live,
                               const std::vector<ComponentEvent<T>>& events)
    {
        const auto& storage = components.get_storage<T>();
        ASSERT_EQ(storage.size(), requested.size());
        std::unordered_set<Entity, EntityHash> seen;
        for (uint32_t i = 0; i < storage.size(); ++i)
        {
            Entity entity = storage.entity_at(i);
            ASSERT_TRUE(seen.insert(entity).second);
            ASSERT_TRUE(entities.is_alive(entity));
            ASSERT_TRUE(requested.contains(entity));
            ASSERT_NE(storage.get(entity), nullptr);
            EXPECT_EQ(*storage.get(entity), requested.at(entity));
            EXPECT_EQ(storage.get_index(entity), i);
        }
        EXPECT_EQ(components.entities_with<T>().size(), requested.size());
        for (Entity entity : live)
        {
            EXPECT_TRUE(entities.is_alive(entity));
            EXPECT_EQ(components.has<T>(entity), requested.contains(entity));
            EXPECT_EQ(components.has_requested<T>(entity), requested.contains(entity));
            EXPECT_EQ(components.get_pending<T>(entity), nullptr);
        }
        for (const auto& [entity, value] : committed)
        {
            if (!requested.contains(entity))
            {
                EXPECT_FALSE(components.has<T>(entity));
                EXPECT_FALSE(components.has_requested<T>(entity));
                EXPECT_EQ(components.get_pending<T>(entity), nullptr);
            }
        }

        // Validate the lifecycle events independently from their global order.
        using Types = std::vector<ComponentEventType>;
        std::unordered_map<Entity, Types, EntityHash> expected, actual;
        std::unordered_map<Entity, uint32_t, EntityHash> actual_modifications;
        for (const auto& [entity, value] : committed)
            if (!requested.contains(entity) || replacements.contains(entity))
                expected[entity].push_back(ComponentEventType::Removed);
        for (const auto& [entity, value] : requested)
            if (!committed.contains(entity) || replacements.contains(entity))
                expected[entity].push_back(ComponentEventType::Added);
        for (const auto& event : events)
        {
            if (event.type == ComponentEventType::Modified)
                ++actual_modifications[event.entity];
            else
                actual[event.entity].push_back(event.type);
        }
        EXPECT_EQ(actual, expected);
        EXPECT_EQ(actual_modifications, modifications);

        committed = requested;
        replacements.clear();
        modifications.clear();
    }
};

// A CPU stand-in for the per-frame GPU buffer. Each slot accumulates every event until reused.
// It independently replays swap metadata to validate event order and indices.
template <typename T> struct FrameBufferMirror
{
    std::vector<ComponentEvent<T>> pending_events;
    std::vector<Entity> dense_entities;
    std::vector<T> values;
    size_t logical_size = 0;

    void capture(const std::vector<ComponentEvent<T>>& events)
    {
        pending_events.insert(pending_events.end(), events.begin(), events.end());
    }

    void synchronize(const ComponentStorage<T>& storage)
    {
        std::unordered_set<uint32_t> dirty_indices;
        for (const auto& event : pending_events)
        {
            switch (event.type)
            {
            case ComponentEventType::Added:
                ASSERT_EQ(std::find(dense_entities.begin(), dense_entities.end(), event.entity), dense_entities.end());
                dense_entities.push_back(event.entity);
                ++logical_size;
                [[fallthrough]];
            case ComponentEventType::Modified:
                if (storage.get(event.entity))
                    dirty_indices.insert(storage.get_index(event.entity));
                break;
            case ComponentEventType::Removed:
            {
                ASSERT_GT(logical_size, 0u);
                ASSERT_EQ(logical_size, dense_entities.size());
                const auto it = std::find(dense_entities.begin(), dense_entities.end(), event.entity);
                ASSERT_NE(it, dense_entities.end());
                const auto index = static_cast<uint32_t>(it - dense_entities.begin());
                const auto last = static_cast<uint32_t>(dense_entities.size() - 1);
                ASSERT_EQ(event.swap_info.exchanged, index != last);
                if (index != last)
                {
                    ASSERT_EQ(event.swap_info.old_index, last);
                    ASSERT_EQ(event.swap_info.new_index, index);
                    dense_entities[index] = dense_entities.back();
                }
                dense_entities.pop_back();
                --logical_size;
                // Match the production implementation, including no-swap removals.
                if (event.swap_info.new_index < storage.size())
                    dirty_indices.insert(event.swap_info.new_index);
                break;
            }
            }
        }

        ASSERT_EQ(logical_size, storage.size());
        ASSERT_EQ(dense_entities.size(), storage.size());
        values.resize(logical_size);
        for (uint32_t index : dirty_indices)
        {
            ASSERT_LT(index, storage.size());
            const T* component = storage.get(storage.entity_at(index));
            ASSERT_NE(component, nullptr);
            values[index] = *component;
        }
        for (uint32_t i = 0; i < storage.size(); ++i)
        {
            SCOPED_TRACE(i);
            EXPECT_EQ(dense_entities[i], storage.entity_at(i));
            const T* component = storage.get(storage.entity_at(i));
            ASSERT_NE(component, nullptr);
            EXPECT_EQ(values[i], *component);
        }
        pending_events.clear();
    }
};

// ============================================================
// RANDOMIZED BATCHED OPERATIONS
// ============================================================

class ComponentSystemStressTest : public ComponentSystemTest, public ::testing::WithParamInterface<uint32_t>
{
};

TEST_P(ComponentSystemStressTest, Stress_RandomizedComponentOperations)
{
    constexpr uint32_t initial_count = 1000;
    constexpr uint32_t operations = 20000;
    constexpr size_t frames_in_flight = 3;
    std::mt19937 rng(GetParam());
    std::vector<Entity> active;
    active.reserve(initial_count + operations);
    std::vector<Entity> destroyed_this_frame;
    ComponentReference<Position> positions;
    ComponentReference<Velocity> velocities;
    ComponentReference<Health> health;
    std::array<FrameBufferMirror<Position>, frames_in_flight> position_frames;
    std::array<FrameBufferMirror<Velocity>, frames_in_flight> velocity_frames;
    std::array<FrameBufferMirror<Health>, frames_in_flight> health_frames;
    size_t frame = 0;
    uint32_t operation_index = 0;

    // Keep every typed storage present, including when empty.
    components.get_storage<Position>();
    components.get_storage<Velocity>();
    components.get_storage<Health>();

    const auto commit_frame = [&]()
    {
        SCOPED_TRACE(::testing::Message()
                     << "seed=" << GetParam() << " frame=" << frame << " operation=" << operation_index);
        positions.validate_before_commit(components, active);
        velocities.validate_before_commit(components, active);
        health.validate_before_commit(components, active);
        update();
        ASSERT_EQ(entities.entity_count(), active.size());
        const auto& pe = component_events<Position>();
        const auto& ve = component_events<Velocity>();
        const auto& he = component_events<Health>();
        positions.validate_after_commit(components, entities, active, pe);
        velocities.validate_after_commit(components, entities, active, ve);
        health.validate_after_commit(components, entities, active, he);
        for (Entity entity : destroyed_this_frame)
        {
            EXPECT_FALSE(entities.is_alive(entity));
            expect_no_component<Position>(entity);
            expect_no_component<Velocity>(entity);
            expect_no_component<Health>(entity);
            EXPECT_FALSE(components.has_requested<Position>(entity));
            EXPECT_FALSE(components.has_requested<Velocity>(entity));
            EXPECT_FALSE(components.has_requested<Health>(entity));
            EXPECT_EQ(components.get_pending<Position>(entity), nullptr);
            EXPECT_EQ(components.get_pending<Velocity>(entity), nullptr);
            EXPECT_EQ(components.get_pending<Health>(entity), nullptr);
        }
        destroyed_this_frame.clear();
        // Accumulate current events once for every GPU frame resource.
        for (size_t i = 0; i < frames_in_flight; ++i)
        {
            position_frames[i].capture(pe);
            velocity_frames[i].capture(ve);
            health_frames[i].capture(he);
        }
        const size_t slot = frame % frames_in_flight;
        position_frames[slot].synchronize(components.get_storage<Position>());
        velocity_frames[slot].synchronize(components.get_storage<Velocity>());
        health_frames[slot].synchronize(components.get_storage<Health>());
        ++frame;
    };

    const auto random_float = [&]() { return static_cast<float>(rng() % 10000); };
    const auto random_position = [&]() { return Position{random_float(), random_float()}; };
    const auto random_velocity = [&]() { return Velocity{random_float(), random_float()}; };
    const auto random_health = [&]() { return Health{static_cast<int>(rng() % 1000)}; };

    // Populate all three storages without committing each addition separately.
    for (uint32_t i = 0; i < initial_count; ++i)
    {
        Entity entity = entities.create_entity();
        active.push_back(entity);
        positions.add(components, entity, random_position());
        if (i % 2 == 0)
            velocities.add(components, entity, random_velocity());
        if (i % 3 == 0)
            health.add(components, entity, random_health());
    }
    ASSERT_NO_FATAL_FAILURE(commit_frame());
    ASSERT_FALSE(HasFailure());

    while (operation_index < operations)
    {
        // Include both ordinary frames and large bursts of structural changes.
        const uint32_t batch = std::min<uint32_t>(1u + static_cast<uint32_t>(rng() % 96), operations - operation_index);
        for (uint32_t j = 0; j < batch; ++j, ++operation_index)
        {
            SCOPED_TRACE(::testing::Message()
                         << "seed=" << GetParam() << " frame=" << frame << " operation=" << operation_index);
            const auto operation = active.empty() ? 0u : static_cast<uint32_t>(rng() % 100);
            if (operation < 12)
            {
                Entity entity = entities.create_entity();
                active.push_back(entity);
                if (rng() % 2 == 0)
                    positions.add(components, entity, random_position());
                continue;
            }
            const size_t index = rng() % active.size();
            const Entity entity = active[index];
            const auto type = rng() % 3;
            if (operation < 35)
            {
                switch (type)
                {
                case 0:
                    positions.add(components, entity, random_position());
                    break;
                case 1:
                    velocities.add(components, entity, random_velocity());
                    break;
                case 2:
                    health.add(components, entity, random_health());
                    break;
                }
            }
            else if (operation < 53)
            {
                switch (type)
                {
                case 0:
                    positions.remove(components, entity);
                    break;
                case 1:
                    velocities.remove(components, entity);
                    break;
                case 2:
                    health.remove(components, entity);
                    break;
                }
            }
            else if (operation < 70)
            {
                // Force replacement/cancellation sequences on a single entity.
                switch (type)
                {
                case 0:
                    positions.remove(components, entity);
                    positions.add(components, entity, random_position());
                    if (rng() % 3 == 0)
                        positions.remove(components, entity);
                    break;
                case 1:
                    velocities.remove(components, entity);
                    velocities.add(components, entity, random_velocity());
                    if (rng() % 3 == 0)
                        velocities.remove(components, entity);
                    break;
                case 2:
                    health.remove(components, entity);
                    health.add(components, entity, random_health());
                    if (rng() % 3 == 0)
                        health.remove(components, entity);
                    break;
                }
            }
            else if (operation < 88)
            {
                switch (type)
                {
                case 0:
                    positions.edit(components, entity, random_position());
                    break;
                case 1:
                    velocities.edit(components, entity, random_velocity());
                    break;
                case 2:
                    health.edit(components, entity, random_health());
                    break;
                }
            }
            else
            {
                ASSERT_TRUE(entities.destroy_entity(entity));
                positions.destroy(entity);
                velocities.destroy(entity);
                health.destroy(entity);
                destroyed_this_frame.push_back(entity);
                active[index] = active.back();
                active.pop_back();
            }
        }
        ASSERT_NO_FATAL_FAILURE(commit_frame());
        ASSERT_FALSE(HasFailure());
    }

    // Drain every frame slot with no new operations; all must converge.
    for (size_t i = 0; i < frames_in_flight; ++i)
    {
        ASSERT_NO_FATAL_FAILURE(commit_frame());
        ASSERT_FALSE(HasFailure());
    }
    for (size_t i = 0; i < frames_in_flight; ++i)
    {
        EXPECT_TRUE(position_frames[i].pending_events.empty());
        EXPECT_TRUE(velocity_frames[i].pending_events.empty());
        EXPECT_TRUE(health_frames[i].pending_events.empty());
    }
}

INSTANTIATE_TEST_SUITE_P(Seeds, ComponentSystemStressTest, ::testing::Values(0xC0FFEEu, 0xDEADBEEFu, 0x12345678u));