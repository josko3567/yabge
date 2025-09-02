#include <stdatomic.h>
#include <string.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>
#include <stdbool.h>

#include <SDL3/SDL_render.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_mutex.h>

#include "../module/engine/ecs/ya_ecs.h"
#include "../module/xmva/ya_ecgen_body.h"
#include "../module/common/ya_result.h"
#include "../module/common/ya_errors.h"
#include "../module/common/ya_ll.h"
#include "../module/common/ya_debug.h"
#include "../module/common/ya_log.h"

#include "../module/engine/components/ya_coord.h"
#include "../module/engine/components/ya_scale.h"
#include "../module/engine/components/ya_rect.h"
#include "../module/engine/components/ya_sprite.h"
#include "../module/engine/components/ya_collision_box.h"
#include "../module/engine/components/ya_text.h"
#include "../module/engine/components/ya_sound.h"

#include "../module/engine/states/ya_state_quit.h"
#include "../module/engine/states/ya_state_deltatime.h"
#include "../module/engine/states/ya_state_entities.h"

#include "../module/engine/systems/ya_system_destroyer.h"
#include "../module/engine/systems/ya_system_sprite_renderer.h"
#include "../module/engine/systems/ya_system_keyboard_event_cleanup.h"
#include "../module/engine/systems/ya_system_collision_detection.h"
#include "../module/engine/systems/ya_system_text_renderer.h"
#include "../module/engine/systems/ya_system_sound_player.h"


YA_ECGEN_BODY(
    ecs, ECS,
    MAX_ENTITIES_REACHED,
        "Entity count reached a size larger than or "
        "equal to YA_ECS_MAX_ENTITIES_ALLOWED",
    MAX_COMPONENTS_REACHED,
        "Component count reached a size larger than "
        "or equal to YA_ECS_MAX_COMPONENTS_ALLOWED",
    MAX_COMPONENTS_FOR_ENTITY_REACHED,
        "Component count for entity reached a size larger "
        "than or equal to YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED",
    MAX_STATES_REACHED,
        "States count for entity reached a size larger "
        "than or equal to YA_ECS_MAX_STATES_ALLOWED",
    ECS_UNINITIALIZED,
        "ya_ecs_init() was not ran therefore a bunch of variables were not initialized.",
    DUPLICATE_OR_NO_COMPONENT,
        "Component contained a index to a entity it was not a part "
        "of or there were multiple components within the referenced "
        "entity with the same component index.",
    EXCESS_INDEX_RELEASES,
        "Index release called even though the filled value is 0.",
    EXCESS_ECS_INITIALIZATION,
        "ya_ecs_init() was attempted to be run more than once."
)

/**
 * ECS Spawner and Destroyer functionality.
 */
ya_ecs_object_type_uid_t
ya_ecs_type_uid_reserver()
{
    static _Atomic ya_ecs_object_type_uid_t value = 1;
    return atomic_fetch_add(&value, 1);
}

struct ya_ecs_entity_entry_st
ya_ecs_entity_array[YA_ECS_MAX_ENTITIES_ALLOWED] = {YA_ECS_COMMON_UNSET_VALUE};

struct ya_ecs_component_entry_st
ya_ecs_component_array[YA_ECS_MAX_COMPONENTS_ALLOWED] = {YA_ECS_COMMON_UNSET_VALUE};

// Initialized from ya_ecs_init() aka. ya_ecs_init_components();
ya_ecs_component_data_t
ya_ecs_component_data_array = nullptr;

struct ya_ecs_state_st
ya_ecs_state_array[YA_ECS_MAX_STATES_ALLOWED] = {0};

YA_LL_DEFINE_BODY(system_list, struct ya_ecs_system_st);

struct ya_ll_system_list_st *
ya_ecs_system_levels[YA_ECS_MAX_SYSTEM_LEVELS] = {0};

SDL_Mutex *ya_ecs_spawning_destoying_rw_lock = nullptr;
_Atomic ya_ecs_entity_t ya_ecs_entity_array_filled = 0;
_Atomic ya_ecs_component_index_t ya_ecs_component_and_component_data_array_filled = 0;

YA_LL_DEFINE_BODY(entity_destroy_queue, ya_ecs_entity_t)
/// NOTE: The destruction queue is sorted such that (next_node < current_node)
/// w/o duplicates.
///
/// Head is not for deletion and contains `YA_ECS_ENTITY_UNSET_VALUE`.
///
/// Head must be initialized with `ya_ecs_init()`.
struct ya_ll_entity_destroy_queue_st *ya_ecs_entity_destroy_queue = nullptr;

YA_LL_DEFINE_BODY(component_destroy_queue, ya_ecs_component_index_t)
/// NOTE: The destruction queue is sorted such that (next_node < current_node)
/// w/o duplicates.
///
/// Head is not for deletion and contains `YA_ECS_COMPONENT_UNSET_VALUE`.
///
/// Head must be initialized with `ya_ecs_init()`.
struct ya_ll_component_destroy_queue_st *ya_ecs_component_destroy_queue = nullptr;

/**
 * Guid ty. shh.
 */
bool
ya_ecs_cuid_is_equal(
    YA_IN ya_ecs_object_type_uid_t i_1,
    YA_IN ya_ecs_object_type_uid_t i_2
) {
    return i_1 == i_2;
}

size_t
ya_ecs_component_data_max_size(
    YA_IN size_t *i_size
) {
    static size_t size = 1;

    if(
        i_size != nullptr &&
        (*i_size) > size
    ) {
        YA_LOG(
            YA_ECS_LOG_NAMESPACE_INFO,
            "New max component size: %zu",
            size
        );
        size = (*i_size);
    }

    return size;
}

[[nodiscard]]
ya_result_t
ya_ecs_entity_add_to_destroy_list(
    YA_IN ya_ecs_entity_t i_entity
) {

    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Attempting to add entity: `%ld` to the destruction list.",
        (int64_t)i_entity // If type changes the printer wont give us a warning
    );

    YA_DEBUG_ASSERT(
        ya_ecs_is_initialized()
    ) {
        returns = YA_ERR_CODE_ONLY(YA_ECS_ERROR_CODE_ECS_UNINITIALIZED);
        goto on_err;
    }

    struct ya_ll_entity_destroy_queue_st
        *node = YA_LL_NEXT(ya_ecs_entity_destroy_queue),
        *prev = ya_ecs_entity_destroy_queue;

    YA_LL_FOREACH(node, dummy) {
        node = dummy;
        if(
            node == nullptr ||
            YA_LL_DATA(node) <= i_entity
        ) {break;}
        prev = dummy;
    }

    // Duplicate destruction requests are allowed due
    // to the inherit unknown nature of user defined systems.
    if(
        node != nullptr &&
        YA_LL_DATA(node) == i_entity
    ) {
        YA_LOG(
            YA_ECS_LOG_NAMESPACE_WARNING,
            "Duplicate entity destruction request, early exit."
        );
        return YA_OK;
    }

    if(
        ya_ll_entity_destroy_queue_spawn_and_append_after_node(
            prev, i_entity
        ) == nullptr
    ) {
        returns = YA_ERR_CODE(
            YA_COMMON_ERROR_CODE_ALLOCATION_FAILED,
                "Failed to allocate node for linked list",
                "ya_ll_entity_destroy_queue_spawn_and_append_after_node returned a nullptr."
        );
        goto on_err;
    }

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Finished. Added entity: `%ld` to the destruction list.",
        (int64_t)i_entity
    );

    return YA_OK;

on_err:

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Failed to add entity: `%ld` to the destruction list.",
        (int64_t)i_entity
    );

    return returns;

}

[[nodiscard]]
ya_result_t
ya_ecs_component_add_to_destroy_list(
    YA_IN ya_ecs_component_index_t i_component_index
) {

    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Attempting to add component: `%ld` to the destruction list.",
        (int64_t)i_component_index // If type changes the printer wont give us a warning
    );

    YA_DEBUG_ASSERT(
        ya_ecs_is_initialized()
    ) {
        returns = YA_ERR_CODE_ONLY(YA_ECS_ERROR_CODE_ECS_UNINITIALIZED);
        goto on_err;
    }

    struct ya_ll_component_destroy_queue_st
        *node = YA_LL_NEXT(ya_ecs_component_destroy_queue),
        *prev = ya_ecs_component_destroy_queue;

    YA_LL_FOREACH(node, dummy) {
        node = dummy;
        if(
            node == nullptr ||
            YA_LL_DATA(node) <= i_component_index
        ) {break;}
        prev = dummy;
    }

    // Duplicate destruction requests are allowed due
    // to the inherit unknown nature of user defined systems.
    if(
        node != nullptr &&
        YA_LL_DATA(node) == i_component_index
    ) {
        YA_LOG(
            YA_ECS_LOG_NAMESPACE_WARNING,
            "Duplicate component destruction request, early exit."
        );
        return YA_OK;
    }

    if(
        ya_ll_component_destroy_queue_spawn_and_append_after_node(
            prev, i_component_index
        ) == nullptr
    ) {
        returns = YA_ERR_CODE(
            YA_COMMON_ERROR_CODE_ALLOCATION_FAILED,
            "Failed to allocate node for linked list",
            "ya_ll_component_destroy_queue_spawn_and_append_after_node returned a nullptr."
        );
        goto on_err;
    }

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Finished. Added component: `%ld` to the destruction list.",
        (int64_t)i_component_index
    );

    return YA_OK;

on_err:

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Failed to add component: `%ld` to the destruction list.",
        (int64_t)i_component_index
    );
    return returns;


}

[[nodiscard]]
ya_result_t
ya_ecs_component_destroy_on_start_of_frame(
    YA_IN ya_ecs_component_index_t i_component_index
) {

    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_INFO,
        "Attempting to postpone %ld's destruction to the start of the next frame.",
        (int64_t)i_component_index
    );

    ya_ecs_entity_t component_array_filled = atomic_load(
        &ya_ecs_component_and_component_data_array_filled
    );

    if(
        i_component_index < 0 ||
        i_component_index >= component_array_filled
    ) {
        returns = YA_ERR_CODE_FORMAT(
            YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA,
            "i_component was not within bounds",
                "i_component: `%ld` was either less than 0 or bigger than or equal "
                "to ya_ecs_component_and_component_data_array_filled: `%ld`",
            (int64_t)i_component_index,
            (int64_t)component_array_filled
        );
        goto on_err;
    }

    // Mainly for queries to understand ts sh dont exist no mo ;_;
    ya_ecs_component_array[i_component_index].flags.destroyed = true;

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_component_add_to_destroy_list(i_component_index),
        result
    ) {
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Finished postponing destruction."
    );

    return YA_OK;

on_err:

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_ERROR,
        "Failed to postpone destruction."
    )

    return returns;
}

[[nodiscard]]
ya_result_t
ya_ecs_entity_destroy_on_start_of_frame(
    YA_IN ya_ecs_entity_t i_entity
) {

    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_INFO,
        "Attempting to postpone %ld's destruction to the start of the next frame.",
        (int64_t)i_entity
    );

    ya_ecs_entity_t entity_array_filled = atomic_load(
        &ya_ecs_entity_array_filled
    );

    if(
        i_entity < 0 ||
        i_entity >= entity_array_filled
    ) {
        returns = YA_ERR_CODE_FORMAT(
            YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA,
            "i_entity was not within bounds",
                "i_entity: `%ld` was either less than 0 or bigger than or equal "
                "to ya_ecs_entity_component_map_filled: `%ld`",
            (int64_t)i_entity,
            (int64_t)entity_array_filled
        );
        goto on_err;
    }

    // Mainly for queries to understand ts sh dont exist no mo ;_;
    ya_ecs_entity_array[i_entity].flags.destroyed = true;

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_entity_add_to_destroy_list(i_entity),
        result
    ) {
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Finished postponing destruction."
    );

    return YA_OK;

on_err:

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_ERROR,
        "Failed to postpone destruction."
    );

    return returns;

}

/*** The actual destructors and spawners. */

[[nodiscard]]
ya_result_t
ya_ecs_entity_array_aquire_index(
    YA_OUT ya_ecs_entity_t *o_entity
) {

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_INFO,
        "Attempting to aquire a new index for the entity array."
    );

    if(o_entity == nullptr)
        return YA_ERR_CODE_ONLY(
            YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA);

    ya_ecs_entity_t current_fill = atomic_load(
        &ya_ecs_entity_array_filled
    );

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Current entity array fill is %ld.",
        (int64_t)current_fill
    );

    do {
        if (current_fill >= YA_ECS_MAX_ENTITIES_ALLOWED)
            return YA_ERR_CODE_ONLY(
                YA_ECS_ERROR_CODE_MAX_ENTITIES_REACHED);
    } while (
        !atomic_compare_exchange_weak(
            &ya_ecs_entity_array_filled,
            &current_fill,
            current_fill + 1
        )
    );

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Finished. Aquired the index: `%ld` for the entity array.",
        (int64_t)current_fill
    );

    *o_entity = current_fill; // -1 cuz its a index

    __auto_type result = ya_ecs_engine_state_entities_update_value_from_global();
    return YA_RESULT_APPEND_TRACE(result);
}

[[nodiscard]]
ya_result_t
ya_ecs_entity_array_release_index()
{

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_INFO,
        "Releasing a index from the entity array."
    );

    ya_ecs_entity_t current_fill = atomic_load(
        &ya_ecs_entity_array_filled
    );

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Current entity array fill is %ld.",
        (int64_t)current_fill
    );

    do {
        if (current_fill == 0)
            return YA_ERR_CODE_ONLY(
                YA_ECS_ERROR_CODE_EXCESS_INDEX_RELEASES);
    } while (
        !atomic_compare_exchange_weak(
            &ya_ecs_entity_array_filled,
            &current_fill,
            current_fill - 1
        )
    );

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Finished. Released the index from the entity array."
    );

    __auto_type result = ya_ecs_engine_state_entities_update_value_from_global();
    return YA_RESULT_APPEND_TRACE(result);
}

[[nodiscard]]
ya_result_t
ya_ecs_component_and_component_data_array_aquire_index(
    YA_OUT ya_ecs_component_index_t *o_index
) {

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_INFO,
        "Attempting to aquire a new index for the component/component data array."
    );

    if(o_index == nullptr)
        return YA_ERR_CODE_ONLY(
            YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA);

    ya_ecs_component_index_t current_fill = atomic_load(
        &ya_ecs_component_and_component_data_array_filled
    );

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Current component/component data array fill is %ld.",
        (int64_t)current_fill
    );

    do {
        if (current_fill >= YA_ECS_MAX_COMPONENTS_ALLOWED)
            return YA_ERR_CODE_ONLY(
                YA_ECS_ERROR_CODE_MAX_ENTITIES_REACHED);
    } while (
        !atomic_compare_exchange_weak(
            &ya_ecs_component_and_component_data_array_filled,
            &current_fill,
            current_fill + 1
        )
    );

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Finished. Aquired the index: `%ld` for the entity array.",
        (int64_t)current_fill
    );

    *o_index = current_fill;

    __auto_type result = ya_ecs_engine_state_components_update_value_from_global();
    return YA_RESULT_APPEND_TRACE(result);
}

[[nodiscard]]
ya_result_t
ya_ecs_component_and_component_data_array_release_index() {

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_INFO,
        "Releasing a index from the entity array."
    );

    ya_ecs_component_index_t current_fill = atomic_load(
        &ya_ecs_component_and_component_data_array_filled
    );

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Current component/component data array fill is %ld.",
        (int64_t)current_fill
    );


    do {
        if (current_fill == 0)
            return YA_ERR_CODE_ONLY(
                YA_ECS_ERROR_CODE_EXCESS_INDEX_RELEASES);
    } while (
        !atomic_compare_exchange_weak(
            &ya_ecs_component_and_component_data_array_filled,
            &current_fill,
            current_fill - 1
        )
    );

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Finished. Released the index from the component/component data array."
    );

    __auto_type result = ya_ecs_engine_state_components_update_value_from_global();
    return YA_RESULT_APPEND_TRACE(result);
}

[[nodiscard]]
ya_result_t
ya_ecs_component_spawn_for_entity_action_no_lock(
    YA_IN ya_ecs_entity_t i_entity,
    YA_IN struct ya_ecs_component_registry_and_data_ast
        i_component_registration_and_data,
    YA_OUT ya_ecs_component_index_t *o0_component_index
) {

    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Spawning component of type_uid: `%ld` for entity: `%ld`.",
        (int64_t)i_component_registration_and_data.registration.type_uid,
        (int64_t)i_entity
    );

    YA_DEBUG_ASSERT(
        i_entity >= 0 &&
        i_entity < YA_ECS_MAX_ENTITIES_ALLOWED
    ) {
        returns = YA_ERR_CODE_FORMAT(
            YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA,
            "i_entity out of bounds",
                "i_entity: `%ld` was out of bounds "
                "(must be between or equal to 0 - %ld [YA_ECS_MAX_ENTITIES_ALLOWED - 1]).",
            (int64_t)i_entity,
            (int64_t)YA_ECS_MAX_ENTITIES_ALLOWED - 1
        );
        goto on_err;
    }

    ya_ecs_component_index_t
        component_index = YA_ECS_COMPONENT_INDEX_UNSET_VALUE;

    if(ya_ecs_entity_array[i_entity].component_count
        >= YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED
    ) {
        returns = YA_ERR_CODE_ONLY(
            YA_ECS_ERROR_CODE_MAX_COMPONENTS_FOR_ENTITY_REACHED);
        goto on_err;
    }

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_component_and_component_data_array_aquire_index(
            &component_index
        ),
        result
    ) {
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_INFO,
        "Copying data to aquired component index: `%ld`.",
        (int64_t)component_index
    );

    // We tie the entity from entity_component_map to the
    // component_index from the component_array and
    // vice versa.

    ya_ecs_entity_array[i_entity].component_index[
        ya_ecs_entity_array[i_entity].component_count
    ] = component_index;

    ya_ecs_entity_array[i_entity].component_count += 1;

    ya_ecs_component_array[component_index].entity = i_entity;

    ya_ecs_component_array[component_index].type_uid
        = i_component_registration_and_data.registration.type_uid;

    ya_ecs_component_array[component_index].sweeper
        = i_component_registration_and_data.registration.sweeper;

    // Clear component data:

    size_t step = ya_ecs_component_data_max_size(nullptr);

    if(i_component_registration_and_data.data == nullptr)
    {
        YA_LOG(
            YA_ECS_LOG_NAMESPACE_INFO,
            "Data is nullptr, memset'ing data to `%ld` (YA_ECS_COMMON_UNSET_VALUE).",
            (int64_t)YA_ECS_COMMON_UNSET_VALUE
        );
        memset(
            (ya_ecs_component_data_array + (component_index * step)),
            YA_ECS_COMMON_UNSET_VALUE,
            i_component_registration_and_data.registration.data_size
        );
    }
    else
    {
        YA_LOG(
            YA_ECS_LOG_NAMESPACE_TRACE,
            "Data is not nullptr, memcpy'ing it."
        );
        memcpy(
            (ya_ecs_component_data_array + (component_index * step)),
            i_component_registration_and_data.data,
            i_component_registration_and_data.registration.data_size
        );
    }

    // Return entity index optionally
    if(o0_component_index != nullptr)
        *o0_component_index = component_index;

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Spawning component of type_uid: `%ld` for entity: `%ld` was successfull.",
        (int64_t)i_component_registration_and_data.registration.type_uid,
        (int64_t)i_entity
    );

    return YA_OK;

on_err:

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Spawning component of type_uid: `%ld` for entity: `%ld` failed.",
        (int64_t)i_component_registration_and_data.registration.type_uid,
        (int64_t)i_entity
    );

    return returns;

}

[[nodiscard]]
ya_result_t
ya_ecs_component_spawn_for_entity_action(
    YA_IN ya_ecs_entity_t i_entity,
    YA_IN struct ya_ecs_component_registry_and_data_ast
        i_component_registration_and_data,
    YA_OUT ya_ecs_component_index_t *o0_component_index
) {

    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Locking up ECS data access & starting action "
        "to spawn component of type_uid: `%ld` for entity: `%ld`.",
        (int64_t)i_component_registration_and_data.registration.type_uid,
        (int64_t)i_entity
    );

    YA_DEBUG_ASSERT(ya_ecs_is_initialized())
    {
        returns = YA_ERR_CODE_ONLY(
            YA_ECS_ERROR_CODE_ECS_UNINITIALIZED);
        goto on_err;
    }

    SDL_LockMutex(ya_ecs_spawning_destoying_rw_lock);

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_component_spawn_for_entity_action_no_lock(
            i_entity,
            i_component_registration_and_data,
            o0_component_index
        ),
        result
    ) {
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    SDL_UnlockMutex(ya_ecs_spawning_destoying_rw_lock);
    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Unlocked ECS data access & the action of spawning "
        "component of type_uid: `%ld` succeeded.",
        (int64_t)i_component_registration_and_data.registration.type_uid
    );

    return YA_OK;

on_err:

    SDL_UnlockMutex(ya_ecs_spawning_destoying_rw_lock);
    YA_LOG(
        YA_ECS_LOG_NAMESPACE_ERROR,
        "Unlocked ECS data access & the action of spawning "
        "component of type_uid: `%ld` failed.",
        (int64_t)i_component_registration_and_data.registration.type_uid
    );

    return returns;

}

[[nodiscard]]
ya_result_t
ya_ecs_entity_spawn_action(
    YA_IN struct ya_ecs_component_registry_and_data_ast
        i_component_registration_and_data[YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED],
    YA_IN size_t i_components_count,
    YA_OUT ya_ecs_entity_t *o0_entity
) {

    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_INFO,
        "Spawning entity with %ld component/s.",
        (int64_t)i_components_count
    );

    YA_DEBUG_BLOCK {
        for(size_t i = 0; i < i_components_count; i++) {
            YA_LOG(
                YA_ECS_LOG_NAMESPACE_TRACE,
                "Entity will spawn component[%ld] of type_uid: `%ld`.",
                (int64_t)i,
                (int64_t)i_component_registration_and_data[i].registration.type_uid
            );
        }
    }

    YA_DEBUG_ASSERT(
        ya_ecs_is_initialized()
    ) {
        returns = YA_ERR_CODE_ONLY(YA_ECS_ERROR_CODE_ECS_UNINITIALIZED);
        goto on_err;
    }

    YA_DEBUG_ASSERT(
        i_components_count >  0 &&
        i_components_count <= YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED
    ) {
        returns = YA_ERR_CODE_FORMAT(
            YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA,
            "i_components_count out of bounds",
                "i_components_count: `%ld` was out of bounds "
                "(must be between or equal to 1 - %ld [YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED]).",
            (int64_t)i_components_count,
            (int64_t)YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED
        );
        goto on_err;
    }

    ya_ecs_entity_t
        entity = YA_ECS_ENTITY_UNSET_VALUE;

    SDL_LockMutex(ya_ecs_spawning_destoying_rw_lock);

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_entity_array_aquire_index(&entity),
        result
    ) {
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Spawing components and copying data to new aquired entity index: `%ld`.",
        (int64_t)entity
    );

    /// TODO: potenialy parallelizable due to aquire_index being thread safe?
    for(size_t i = 0; i < i_components_count; i++)
    {

        YA_LOG(
            YA_ECS_LOG_NAMESPACE_TRACE,
            "Spawning component[%ld] of type_uid: `%ld`.",
            (int64_t)i,
            (int64_t)i_component_registration_and_data[i].registration.type_uid
        );

        YA_RESULT_ON_ERR_EXT(
            ya_ecs_component_spawn_for_entity_action_no_lock(
                entity,
                i_component_registration_and_data[i],
                nullptr
            ),
            result
        ) {
            returns = YA_RESULT_APPEND_TRACE(result);
            goto on_err;
        }

    }

    if(o0_entity != nullptr)
        *o0_entity = entity;

    SDL_UnlockMutex(ya_ecs_spawning_destoying_rw_lock);
    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Successfully spawned the entity."
    );

    return YA_OK;

on_err:

    SDL_UnlockMutex(ya_ecs_spawning_destoying_rw_lock);
    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Failed to spawned the entity."
    );

    return returns;

}

[[nodiscard]]
ya_result_t
ya_ecs_component_destroy_action_no_lock(
    ya_ecs_component_index_t i_component_index
) {

    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Destroying component at index: `%ld`.",
        (int64_t)i_component_index
    );

    YA_DEBUG_ASSERT(
        ya_ecs_is_initialized()
    ) {
        returns = YA_ERR_CODE_ONLY(YA_ECS_ERROR_CODE_ECS_UNINITIALIZED);
    }

    YA_DEBUG_ASSERT(
        i_component_index >= 0 &&
        i_component_index < YA_ECS_MAX_COMPONENTS_ALLOWED
    ) {
        returns = YA_ERR_CODE_FORMAT(
            YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA,
            "i_component_index out of bounds",
                "i_component_index: `%ld` was out of bounds "
                "(must be between or equal to 0 - %ld [YA_ECS_MAX_COMPONENTS_ALLOWED - 1]).",
            (int64_t)i_component_index,
            (int64_t)YA_ECS_MAX_COMPONENTS_ALLOWED - 1
        );
        goto on_err;
    }

    ya_ecs_component_index_t
        array_filled = atomic_load(&ya_ecs_component_and_component_data_array_filled),
        last_component_index = array_filled - 1;
    size_t
        step = ya_ecs_component_data_max_size(nullptr);

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_component_and_component_data_array_release_index(),
        result
    ) {
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Released a index from the component/component data array."
    );

    __auto_type entity = ya_ecs_component_array[i_component_index].entity;

    ya_ecs_component_per_entity_index_t
        indexes_passed = 0,
        indexes_filled = 0,
        deletions      = 0;

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Finding and removing the component from its related entity: `%ld`.",
        (int64_t)entity
    );

    for(
        ;
        indexes_passed < ya_ecs_entity_array[entity].component_count;
        indexes_passed++
    ) {
        if(
            ya_ecs_entity_array[entity].component_index[indexes_passed]
                == i_component_index
        ) {
            ya_ecs_entity_array[entity].component_index[indexes_filled]
                = YA_ECS_COMMON_UNSET_VALUE;
            deletions++;
            continue; // Continue if it matched.
        }
        ya_ecs_entity_array[entity].component_index[indexes_filled]
            = ya_ecs_entity_array[entity].component_index[indexes_passed];

        ya_ecs_entity_array[entity].component_index[indexes_passed]
            = YA_ECS_COMPONENT_INDEX_UNSET_VALUE;

        indexes_filled++;
    }

    if(deletions != 1) {
        returns = YA_ERR_CODE_FORMAT(
            YA_ECS_ERROR_CODE_DUPLICATE_OR_NO_COMPONENT,
            "More or 0 deletions",
                "Deleted %d component/s of the same type.",
                deletions
        );
        goto on_err;
    }

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Removed the component from its related entity: `%ld`.",
        (int64_t)entity
    );

    ya_ecs_entity_array[entity].component_count -= 1;

    /// We destroy all entities with no componentes, since we can't query for them
    /// unless they are destroyed here they will just be extra unused memory.
    if (
        ya_ecs_entity_array[entity].component_count == 0 &&
        // Skips needing to handle duplicate entity destruction request.
        ya_ecs_entity_array[entity].flags.destroyed == false
    ) {
        YA_LOG(
            YA_ECS_LOG_NAMESPACE_TRACE,
            "Deleting entity since entity: `%ld` contains 0 components.",
            (int64_t)entity
        );

        YA_RESULT_ON_ERR_EXT(
            ya_ecs_entity_destroy(entity),
            result
        ) {
            returns = YA_RESULT_APPEND_TRACE(result);
            goto on_err;
        }
    }

    /*** Cleanup component data */
    if(ya_ecs_component_array[i_component_index].sweeper != nullptr) {
        YA_RESULT_ON_ERR_EXT(
            ya_ecs_component_array[i_component_index].sweeper(
                (ya_ecs_component_data_t)
                    (ya_ecs_component_data_array + (i_component_index*step))
            ),
            result
        ) {
            returns = YA_RESULT_APPEND_TRACE(result);
            goto on_err;
        }
    }

    // Copy over the last index...
    if(i_component_index != last_component_index)
    {
        YA_LOG(
            YA_ECS_LOG_NAMESPACE_TRACE,
            "Swaping data from the last component index to our current "
            "deleted component index: `%ld` -> `%ld`.",
                (int64_t)last_component_index,
                (int64_t)i_component_index
        );

        __auto_type entity = ya_ecs_component_array[last_component_index].entity;

        bool updated = false;
        for(
            ya_ecs_component_per_entity_index_t i = 0;
            i < ya_ecs_entity_array[entity].component_count;
            i++
        ) {
            if(
                ya_ecs_entity_array[entity].component_index[i]
                    == last_component_index
            ) {
                ya_ecs_entity_array[entity].component_index[i]
                    = i_component_index;
                updated = true;
                break;
            }
        }

        if(updated != true) {
            returns = YA_ERR(
                "Component not found",
                "Last component in the array was not contained in its entity!"
            );
            goto on_err;
        }

        // ya_ecs_component_array[i_component_index].entity
        //     = ya_ecs_component_array[last_component_index].entity;

        // ya_ecs_component_array[i_component_index].type_uid
        //     = ya_ecs_component_array[last_component_index].type_uid; // TODO: OTHER SH

        memcpy(
            &(ya_ecs_component_array[i_component_index]),
            &(ya_ecs_component_array[last_component_index]),
            sizeof(struct ya_ecs_component_entry_st)
        );

        memcpy(
            ya_ecs_component_data_array + (i_component_index*step),
            ya_ecs_component_data_array + (last_component_index*step),
            step
        );
    }
    else
    {
        YA_LOG(
            YA_ECS_LOG_NAMESPACE_TRACE,
            "The index that was destroyed was the last index, no swap needed."
        );
    }


    YA_DEBUG_BLOCK {
        // Cleanup last index (debug only)
        YA_LOG(
            YA_ECS_LOG_NAMESPACE_TRACE,
            "memset'ing the previous last index. (debug only)."
        );
        ya_ecs_component_array[last_component_index].entity   = YA_ECS_COMMON_UNSET_VALUE;
        ya_ecs_component_array[last_component_index].type_uid = YA_ECS_COMMON_UNSET_VALUE;
        memset(
            ya_ecs_component_data_array + (last_component_index*step),
            YA_ECS_COMMON_UNSET_VALUE,
            step
        );
    }

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Successfully destroyed the component."
    );

    return YA_OK;

on_err:

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_ERROR,
        "Failed to destroy the component."
    );

    return returns;

}


[[nodiscard]]
ya_result_t
ya_ecs_component_destroy_action(
    ya_ecs_component_index_t i_component_index
) {

    ya_result_t returns = YA_ERR_CODE_ONLY(YA_ECS_ERROR_CODE_ECS_UNINITIALIZED);

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Locking up ECS data access & starting action "
        "to destroy component: `%ld`.",
        (int64_t)i_component_index
    );

    YA_DEBUG_ASSERT(
        ya_ecs_is_initialized()
    ) {
        returns = YA_ERR_CODE_ONLY(YA_ECS_ERROR_CODE_ECS_UNINITIALIZED);
        goto on_err;
    }

    SDL_LockMutex(ya_ecs_spawning_destoying_rw_lock);

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_component_destroy_action_no_lock(i_component_index),
        result
    ) {
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    SDL_UnlockMutex(ya_ecs_spawning_destoying_rw_lock);
    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Unlocked ECS data access & the action of destroying "
        "component: `%ld` succeeded.",
        (int64_t)i_component_index
    );
    return YA_OK;

on_err:

    SDL_UnlockMutex(ya_ecs_spawning_destoying_rw_lock);
    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Unlocked ECS data access & the action of destroying "
        "component: `%ld` failed.",
        (int64_t)i_component_index
    );
    return returns;

}

[[nodiscard]]
ya_result_t
ya_ecs_entity_destroy_action(
    ya_ecs_entity_t i_entity
) {

    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Locking up ECS data access & starting action "
        "to destroy entity: `%ld`.",
        (int64_t)i_entity
    );

    YA_DEBUG_ASSERT(
        ya_ecs_is_initialized()
    ) {
        returns = YA_ERR_CODE_ONLY(YA_ECS_ERROR_CODE_ECS_UNINITIALIZED);
        goto on_err;
    }

    ya_ecs_entity_t
        map_filled  = atomic_load(&ya_ecs_entity_array_filled),
        last_entity = map_filled - 1;

    YA_DEBUG_ASSERT(
        i_entity >= 0 &&
        i_entity < map_filled
    ) {
        returns = YA_ERR_CODE(
            YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA,
            "Invalid entity",
            "Entity id (index) was bigger than the filled value."
        );
        goto on_err;
    }

    SDL_LockMutex(ya_ecs_spawning_destoying_rw_lock);

    while(ya_ecs_entity_array[i_entity].component_count != 0) {
        YA_RESULT_ON_ERR_EXT(
            ya_ecs_component_destroy_action_no_lock(
                ya_ecs_entity_array[i_entity].component_index[0]
            ),
            result
        ) {
            returns = YA_RESULT_APPEND_TRACE(result);
            goto on_err;
        }
    }

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_entity_array_release_index(),
        result
    ) {
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    if(i_entity != last_entity) {

        // Since memset arguments are __restrict the if statment isn't optional.
        memcpy(
            &ya_ecs_entity_array[i_entity],
            &ya_ecs_entity_array[last_entity],
            sizeof(struct ya_ecs_entity_entry_st)
        );
        // ya_ecs_entity_array[i_entity].component_count
        //     = ya_ecs_entity_array[last_entity].component_count;

        memcpy(
            ya_ecs_entity_array[i_entity].component_index,
            ya_ecs_entity_array[last_entity].component_index,
            sizeof(ya_ecs_entity_array[i_entity].component_index)
        );

        for(
            ya_ecs_component_per_entity_index_t i = 0;
            i < ya_ecs_entity_array[i_entity].component_count;
            i++
        ) {
            ya_ecs_component_array[
                ya_ecs_entity_array[i_entity].component_index[i]
            ].entity = i_entity;
        }
    }

    ya_ecs_entity_array[last_entity].component_count
        = YA_ECS_COMMON_UNSET_VALUE;

    memset(
        ya_ecs_entity_array[last_entity].component_index,
        YA_ECS_COMMON_UNSET_VALUE,
        sizeof(ya_ecs_entity_array[last_entity].component_index)
    );

    SDL_UnlockMutex(ya_ecs_spawning_destoying_rw_lock);
    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Unlocked ECS data access & the action of destroying "
        "entity: `%ld` succeeded.",
        (int64_t)i_entity
    );

    return YA_OK;

on_err:

    SDL_UnlockMutex(ya_ecs_spawning_destoying_rw_lock);
    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Unlocked ECS data access & the action of destroying "
        "entity: `%ld` failed.",
        (int64_t)i_entity
    );

    return returns;
}

[[nodiscard]]
ya_result_t
ya_ecs_entity_spawn(
    YA_IN struct ya_ecs_component_registry_and_data_ast
        i_component_registration_and_data[YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED],
    YA_IN size_t i_components_count,
    YA_OUT ya_ecs_entity_t *o0_entity
) {

    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Transfering entity spawn request to function "
        "ya_ecs_entity_spawn_action."
    );

    YA_DEBUG_ASSERT(
        ya_ecs_is_initialized()
    ) {
        returns = YA_ERR_CODE_ONLY(YA_ECS_ERROR_CODE_ECS_UNINITIALIZED);
        goto on_err;
    }

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_entity_spawn_action(
            i_component_registration_and_data,
            i_components_count,
            o0_entity
        ),
        result
    ) {
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Function whom the entity spawn request was transfered "
        "to succeeded."
    );

    return YA_OK;

on_err:

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_ERROR,
        "Function whom the entity spawn request was transfered "
        "to failed."
    );

    return returns;

}

[[nodiscard]]
ya_result_t
ya_ecs_entity_destroy(
    YA_IN ya_ecs_entity_t i_entity
) {

    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Transfering entity destruction request to function "
        "ya_ecs_entity_destroy_on_start_of_frame."
    );

    YA_DEBUG_ASSERT(
        ya_ecs_is_initialized()
    ) {
        returns = YA_ERR_CODE_ONLY(YA_ECS_ERROR_CODE_ECS_UNINITIALIZED);
        goto on_err;
    }

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_entity_destroy_on_start_of_frame(
            i_entity
        ),
        result
    ) {
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Function whom the entity destruction request was transfered "
        "to succeeded."
    );

    return YA_OK;

on_err:

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_ERROR,
        "Function whom the entity destruction request was transfered "
        "to failed."
    );

    return returns;

}

[[nodiscard]]
ya_result_t
ya_ecs_component_spawn_for_entity(
    YA_IN ya_ecs_entity_t i_entity,
    YA_IN struct ya_ecs_component_registry_and_data_ast
        i_component_registration_and_data,
    YA_OUT ya_ecs_component_index_t *o0_component_index
) {

    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Transfering component spawn request to function "
        "ya_ecs_component_spawn_for_entity_action."
    );

    YA_DEBUG_ASSERT(
        ya_ecs_is_initialized()
    ) {
        returns = YA_ERR_CODE_ONLY(YA_ECS_ERROR_CODE_ECS_UNINITIALIZED);
        goto on_err;
    }

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_component_spawn_for_entity_action(
            i_entity,
            i_component_registration_and_data,
            o0_component_index
        ),
        result
    ) {
        returns = YA_ERR_CODE_ONLY(YA_ECS_ERROR_CODE_ECS_UNINITIALIZED);
        goto on_err;
    }

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Function whom the component spawn request was transfered "
        "to succeeded."
    );

    return YA_OK;

on_err:

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_ERROR,
        "Function whom the component spawn request was transfered "
        "to failed."
    );

    return returns;

}

[[nodiscard]]
ya_result_t
ya_ecs_component_destroy(
    YA_IN ya_ecs_component_index_t i_component
) {

    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Transfering component destruction request to function "
        "ya_ecs_component_destroy_on_start_of_frame."
    );

    YA_DEBUG_ASSERT(
        ya_ecs_is_initialized()
    ) {
        returns = YA_ERR_CODE_ONLY(YA_ECS_ERROR_CODE_ECS_UNINITIALIZED);
        goto on_err;
    }
    YA_RESULT_ON_ERR_EXT(
        ya_ecs_component_destroy_on_start_of_frame(
            i_component
        ),
        result
    ) {
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Function whom the component destruction request was transfered "
        "to succeeded."
    );

    return YA_OK;

on_err:

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_ERROR,
        "Function whom the component destruction request was transfered "
        "to failed."
    );

    return returns;

}

/***
 * System, system list, etc...
 ***/

#define YA_ECS_USER_TO_TRUE_SYSTEM_LEVEL_INDEX_FAST( \
    i_user_index \
) \
(YA_ECS_SYSTEM_INDEX_OFFSET + i_user_index)

[[nodiscard]]
ya_result_t
ya_ecs_user_to_true_system_level_index(
    YA_IN ya_ecs_user_system_level_index_t i_user_index,
    YA_OUT ya_ecs_true_system_level_index_t *o_true_index
) {
    YA_DEBUG_ASSERT(
        i_user_index < YA_ECS_MAX_USER_DEFINED_SYSTEM_LEVELS &&
        o_true_index != nullptr
    ) {
        return YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA);
    }
    *o_true_index = YA_ECS_USER_TO_TRUE_SYSTEM_LEVEL_INDEX_FAST(i_user_index);
    return YA_OK;
}

#define YA_ECS_RELATIVE_TO_TRUE_SYSTEM_LEVEL_INDEX_FAST( \
    i_relative_index \
) ( \
    i_relative_index < 0 ? \
        (-(i_relative_index)) - 1 : \
        YA_ECS_USER_TO_TRUE_SYSTEM_LEVEL_INDEX_FAST(i_relative_index) \
)

[[nodiscard]]
ya_result_t
ya_ecs_relative_to_true_system_level_index(
    YA_IN ya_ecs_relative_system_level_index_t i_relative_index,
    YA_OUT ya_ecs_true_system_level_index_t *o_true_index
) {
    YA_DEBUG_ASSERT(
        i_relative_index >= -YA_ECS_MAX_ENGINE_DEFINED_SYSTEM_LEVELS &&
        i_relative_index <   YA_ECS_MAX_USER_DEFINED_SYSTEM_LEVELS &&
        o_true_index != nullptr
    ) {
        return YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA);
    }

    *o_true_index = YA_ECS_RELATIVE_TO_TRUE_SYSTEM_LEVEL_INDEX_FAST(i_relative_index);
    return YA_OK;
}

[[nodiscard]]
ya_result_t
ya_ecs_system_add_to_relative_level(
    YA_IN struct ya_ecs_system_st i_system,
    YA_IN ya_ecs_relative_system_level_index_t i_relative_level_index
) {

    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_INFO,
        "Adding system of type_uid: `%ld` to a relative (%s) level: `%ld`.",
        (int64_t)i_system.type_uid,
        i_relative_level_index < 0 ? "engine" : "user",
        (int64_t)i_relative_level_index
    );

    YA_DEBUG_ASSERT(
        ya_ecs_is_initialized()
    ) {
        returns = YA_ERR_CODE_ONLY(YA_ECS_ERROR_CODE_ECS_UNINITIALIZED);
        goto on_err;
    }

    ya_ecs_true_system_level_index_t true_level_index = 0;
    YA_RESULT_ON_ERR_EXT(
        ya_ecs_relative_to_true_system_level_index(
            i_relative_level_index,
            &true_level_index
        ),
        result
    ) {
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    if (
        ya_ll_system_list_spawn_and_append_after_node(
            ya_ecs_system_levels[true_level_index],
            i_system
        ) == nullptr
    ) {
        returns = YA_ERR_CODE_ONLY(
            YA_COMMON_ERROR_CODE_ALLOCATION_FAILED);
        goto on_err;
    }

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_INFO,
        "ADDED system of type_uid: `%ld` to a relative (%s) level: `%ld`!",
        (int64_t)i_system.type_uid,
        i_relative_level_index < 0 ? "engine" : "user",
        (int64_t)i_relative_level_index
    );

    return YA_OK;

on_err:

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_ERROR,
        "Couldn't add new system to a relative level."
    );

    return returns;

}

[[nodiscard]]
ya_result_t
ya_ecs_system_add_to_user_level(
    YA_IN struct ya_ecs_system_st i_system,
    YA_IN ya_ecs_user_system_level_index_t i_user_level_index
) {

    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_INFO,
        "Adding system of type_uid: `%ld` to a user level.",
        (int64_t)i_system.type_uid
    );

    YA_DEBUG_ASSERT(
        ya_ecs_is_initialized()
    ) {
        returns = YA_ERR_CODE_ONLY(YA_ECS_ERROR_CODE_ECS_UNINITIALIZED);
        goto on_err;
    }

    ya_ecs_true_system_level_index_t true_level_index = 0;
    YA_RESULT_ON_ERR_EXT(
        ya_ecs_user_to_true_system_level_index(
            i_user_level_index,
            &true_level_index
        ),
        result
    ) {
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    if (
        ya_ll_system_list_spawn_and_append_after_node(
            ya_ecs_system_levels[true_level_index],
            i_system
        ) == nullptr
    ) {
        returns = YA_ERR_CODE_ONLY(
            YA_COMMON_ERROR_CODE_ALLOCATION_FAILED);
        goto on_err;
    }

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_INFO,
        "Added system of type_uid: `%ld` to a user level.",
        (int64_t)i_system.type_uid
    );

    return YA_OK;

on_err:

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_ERROR,
        "Couldn't add new system to a user level."
    );

    return returns;

}

[[nodiscard]]
ya_result_t
ya_ecs_state_add(
    YA_IN struct ya_ecs_state_st i_state
) {

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_INFO,
        "Adding state of type: `%ld` & type_uid: `%ld`.",
        (int64_t)i_state.type,
        (int64_t)i_state.type_uid
    );

    for(ya_ecs_state_index_t i = 0; i < YA_ECS_MAX_STATES_ALLOWED; i++)
    {
        if(ya_ecs_state_array[i].type_uid == 0)
        {
            memcpy(
                &(ya_ecs_state_array[i]),
                &i_state,
                sizeof(struct ya_ecs_state_st)
            );

            YA_LOG(
                YA_ECS_LOG_NAMESPACE_INFO,
                "Added state of type: `%ld` & type_uid: `%ld`, on state_index: `%ld`",
                (int64_t)i_state.type,
                (int64_t)i_state.type_uid,
                (int64_t)i
            );

            return YA_OK;
        }
    }

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_ERROR,
        "Couldn't add new state."
    );

    return YA_ERR_CODE_ONLY(YA_ECS_ERROR_CODE_MAX_STATES_REACHED);

}

[[nodiscard]]
ya_result_t
ya_ecs_state_remove(
    YA_IN struct ya_ecs_state_st i_state
) {

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_INFO,
        "Removing state of type: `%ld` & type_uid: `%ld`.",
        (int64_t)i_state.type,
        (int64_t)i_state.type_uid
    );

    for(ya_ecs_state_index_t i = 0; i < YA_ECS_MAX_STATES_ALLOWED; i++)
    {
        if(ya_ecs_state_array[i].type_uid == i_state.type_uid)
        {
            memset(
                &(ya_ecs_state_array[i]),
                YA_ECS_COMMON_UNSET_VALUE,
                sizeof(struct ya_ecs_state_st)
            );

            YA_LOG(
                YA_ECS_LOG_NAMESPACE_INFO,
                "Removed state of type: `%ld` & type_uid: `%ld`, on state_index: `%ld`",
                (int64_t)i_state.type,
                (int64_t)i_state.type_uid,
                (int64_t)i
            );

            return YA_OK;
        }
    }

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_ERROR,
        "State was not found."
    );

    return YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA);
}


ya_result_t
ya_ecs_system_run_all_systems()
{
    YA_LOG(
        YA_ECS_LOG_NAMESPACE_INFO,
        "Running all added systems."
    );

    /// Run preamble engine systems.
    for(
        ya_ecs_relative_system_level_index_t i = YA_ECS_ENGINE_PREAMBLE_SYSTEM_LEVELS_START;
        i >= YA_ECS_ENGINE_PREAMBLE_SYSTEM_LEVELS_END;
        i--
    ) {
        __auto_type
            true_i = YA_ECS_RELATIVE_TO_TRUE_SYSTEM_LEVEL_INDEX_FAST(i);
        ya_result_t
            returns = YA_ERR_CODE_ONLY(
                YA_COMMON_ERROR_CODE_UNKNOWN);
        bool
            has_error = false;

        YA_LL_FOREACH(
            YA_LL_NEXT(ya_ecs_system_levels[true_i]),
            system
        ) {
            YA_LOG(
                YA_ECS_LOG_NAMESPACE_INFO,
                "Running preamble engine system of type_uid: `%ld`, at relative level: `%ld`",
                (int64_t)YA_LL_DATA(system).type_uid,
                (int64_t)i
            );
            YA_RESULT_ON_ERR_EXT(
                YA_LL_DATA(system).function(),
                result
            ) {
                {
                    has_error = true;
                    returns = YA_RESULT_APPEND_TRACE(result);
                }
            }
        }
        if (has_error) {
            return returns;
        }
    }

    /// Run user systems.
    for(
        ya_ecs_user_system_level_index_t i = 0;
        i < YA_ECS_MAX_USER_DEFINED_SYSTEM_LEVELS;
        i++
    ) {
        __auto_type
            true_i = YA_ECS_USER_TO_TRUE_SYSTEM_LEVEL_INDEX_FAST(i);
        ya_result_t
            returns = YA_ERR_CODE_ONLY(
                YA_COMMON_ERROR_CODE_UNKNOWN);
        bool
            has_error = false;

        YA_LL_FOREACH(
            YA_LL_NEXT(ya_ecs_system_levels[true_i]),
            system
        ) {
            YA_LOG(
                YA_ECS_LOG_NAMESPACE_INFO,
                "Running user system of type_uid: `%ld`, at relative level: `%ld`",
                (int64_t)YA_LL_DATA(system).type_uid,
                (int64_t)i
            );
            YA_RESULT_ON_ERR_EXT(
                YA_LL_DATA(system).function(),
                result
            ) {
                {
                    has_error = true;
                    returns = YA_RESULT_APPEND_TRACE(result);
                }
            }
        }
        if (has_error) {
            return returns;
        }
    }

    /// Run postamble engine systems.
    for(
        ya_ecs_relative_system_level_index_t i = YA_ECS_ENGINE_POSTAMBLE_SYSTEM_LEVELS_START;
        i >= YA_ECS_ENGINE_POSTAMBLE_SYSTEM_LEVELS_END;
        i--
    ) {
        __auto_type
            true_i = YA_ECS_RELATIVE_TO_TRUE_SYSTEM_LEVEL_INDEX_FAST(i);

        ya_result_t
            returns = YA_ERR_CODE_ONLY(
                YA_COMMON_ERROR_CODE_UNKNOWN);
        bool
            has_error = false;

        YA_LL_FOREACH(
            YA_LL_NEXT(ya_ecs_system_levels[true_i]),
            system
        ) {
            YA_LOG(
                YA_ECS_LOG_NAMESPACE_INFO,
                "Running postamble engine system of type_uid: `%ld`, at relative level: `%ld`",
                (int64_t)YA_LL_DATA(system).type_uid,
                (int64_t)i
            );
            YA_RESULT_ON_ERR_EXT(
                YA_LL_DATA(system).function(),
                result
            ) {
                {
                    has_error = true;
                    returns = YA_RESULT_APPEND_TRACE(result);
                }
            }
        }
        if (has_error) {
            return returns;
        }
    }

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_INFO,
        "Finished running all systems!"
    );

    return YA_OK;
}

bool
ya_ecs_is_initialized()
{

    return (
        ya_ecs_component_data_array       != nullptr &&
        ya_ecs_spawning_destoying_rw_lock != nullptr &&
        ya_ecs_entity_destroy_queue       != nullptr &&
        ya_ecs_component_destroy_queue    != nullptr &&
        ({
            size_t ya_ecs_levels_initialized = 0;
            for(
                size_t i = 0;
                i < YA_ECS_MAX_SYSTEM_LEVELS;
                ya_ecs_system_levels[i] == nullptr ? ya_ecs_levels_initialized++ : 0, i++
            );
            ya_ecs_levels_initialized;
        }) == 0
    );
}

bool
ya_ecs_is_partialy_initialized()
{
    return (
        ya_ecs_component_data_array       != nullptr ||
        ya_ecs_spawning_destoying_rw_lock != nullptr ||
        ya_ecs_entity_destroy_queue       != nullptr ||
        ya_ecs_component_destroy_queue    != nullptr ||
        ({
            size_t ya_ecs_levels_initialized = 0;
            for(
                size_t i = 0;
                i < YA_ECS_MAX_SYSTEM_LEVELS;
                ya_ecs_system_levels[i] == nullptr ? ya_ecs_levels_initialized++ : 0,  i++
            );
            ya_ecs_levels_initialized;
        }) == 0
    );
}

[[nodiscard]]
ya_common_result_t
ya_ecs_init()
{
    if(ya_ecs_is_initialized()) {
        return YA_ERR_CODE_ONLY(YA_ECS_ERROR_CODE_EXCESS_ECS_INITIALIZATION);
    }

    if(ya_ecs_is_partialy_initialized()) {
        return YA_ERR_CODE(
            YA_ECS_ERROR_CODE_EXCESS_ECS_INITIALIZATION,
            "ECS was partialy initialized",
            "ya_ecs_is_partialy_initialized() returned true."
        );
    }

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_INFO,
        "Starting ECS initialization."
    );

    ya_ecs_pre_init();

    ya_ecs_spawning_destoying_rw_lock = SDL_CreateMutex();

    __auto_type size = ya_ecs_component_data_max_size(nullptr);
    size_t allocation_size = YA_ECS_MAX_COMPONENTS_ALLOWED * size;
    ya_ecs_component_data_array = malloc(allocation_size);

    if(ya_ecs_component_data_array == nullptr) {
        return YA_ERR_CODE(
            YA_COMMON_ERROR_CODE_ALLOCATION_FAILED,
            "ya_ecs_component_data_array was not initialized.",
            "calloc returned a nullptr when attempting to initialize ya_ecs_component_data_array."
        );
    }

    ya_ecs_entity_destroy_queue = ya_ll_entity_destroy_queue_spawn_node(YA_ECS_ENTITY_UNSET_VALUE);

    if(ya_ecs_entity_destroy_queue == nullptr) {
        return YA_ERR_CODE(
            YA_COMMON_ERROR_CODE_ALLOCATION_FAILED,
            "ya_ecs_entity_destroy_queue was not initialized.",
                "ya_ll_entity_destroy_queue_spawn_node() returned a nullptr "
                "when attempting to initialize ya_ecs_entity_destroy_queue."
        );
    }

    ya_ecs_component_destroy_queue = ya_ll_component_destroy_queue_spawn_node(YA_ECS_COMPONENT_INDEX_UNSET_VALUE);

    if(ya_ecs_component_destroy_queue == nullptr) {
        return YA_ERR_CODE(
            YA_COMMON_ERROR_CODE_ALLOCATION_FAILED,
            "ya_ecs_component_destroy_queue was not initialized.",
                "ya_ll_component_destroy_queue_spawn_node() returned a nullptr "
                "when attempting to initialize ya_ecs_component_destroy_queue."
        );
    }

    for(
        ya_ecs_relative_system_level_index_t i = -YA_ECS_MAX_ENGINE_DEFINED_SYSTEM_LEVELS;
        i < YA_ECS_MAX_USER_DEFINED_SYSTEM_LEVELS;
        i++
    ) {

        __auto_type index = YA_ECS_RELATIVE_TO_TRUE_SYSTEM_LEVEL_INDEX_FAST(i);
        ya_ecs_system_levels[index] = ya_ll_system_list_spawn_node((struct ya_ecs_system_st) {0});

        if(ya_ecs_system_levels[index] == nullptr) {
            return YA_ERR_CODE_FORMAT(
                YA_COMMON_ERROR_CODE_ALLOCATION_FAILED,
                "ya_ecs_system_levels[index] was not initialized.",
                    "ya_ll_system_list_spawn_node() returned a nullptr "
                    "when attempting to initialize ya_ecs_system_levels[%d].",
                index
            );
        }

    }

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_INFO,
        "ECS initialization was successfull, running post init script."
    );

    ya_result_t result = ya_ecs_post_init();
    return YA_RESULT_APPEND_TRACE(result);

}


ya_result_t
ya_ecs_post_init()
{

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_INFO,
        "Starting post ECS init script."
    );

/*** FINALIZE SYSTEMS: */

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Finalizing systems..."
    );

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_system_delayed_entity_destroyer_add(), result
    ) {return YA_RESULT_APPEND_TRACE(result);}

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_system_delayed_component_destroyer_add() ,result
    ) {return YA_RESULT_APPEND_TRACE(result);}

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_engine_system_sprite_renderer_finalize_and_add() ,result
    ) {return YA_RESULT_APPEND_TRACE(result);}

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_engine_system_keyboard_event_cleanup_finalize_and_add() ,result
    ) {return YA_RESULT_APPEND_TRACE(result);}

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_engine_system_collision_detection_finalize_and_add() ,result
    ) {return YA_RESULT_APPEND_TRACE(result);}

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_engine_system_text_renderer_finalize_and_add() ,result
    ) {return YA_RESULT_APPEND_TRACE(result);}

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_engine_system_sound_player_finalize_and_add() ,result
    ) {return YA_RESULT_APPEND_TRACE(result);}


/*** FINALIZE STATES: */

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Finalizing states..."
    );

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_engine_state_quit_registration_finalize_and_add(), result
    ) {return YA_RESULT_APPEND_TRACE(result);}

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_engine_state_deltatime_registration_finalize_and_add(), result
    ) {return YA_RESULT_APPEND_TRACE(result);}

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_engine_state_framerate_registration_finalize_and_add(), result
    ) {return YA_RESULT_APPEND_TRACE(result);}

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_engine_state_components_registration_finalize_and_add(), result
    ) {return YA_RESULT_APPEND_TRACE(result);}

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_engine_state_entities_registration_finalize_and_add(), result
    ) {return YA_RESULT_APPEND_TRACE(result);}

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_INFO,
        "Finished post ECS init script!"
    );

    return YA_OK;
}


void
ya_ecs_pre_init()
{

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_INFO,
        "Starting pre ECS init script."
    );

/*** FINALIZE COMPONENTS: */

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_TRACE,
        "Finalizing components..."
    );

    ya_ecs_engine_component_coord_finalize();
    ya_ecs_engine_component_scale_finalize();
    ya_ecs_engine_component_rect_finalize();
    ya_ecs_engine_component_sprite_finalize();
    ya_ecs_engine_component_collision_box_finalize();
    ya_ecs_engine_component_text_finalize();
    ya_ecs_engine_component_sound_finalize();

    YA_LOG(
        YA_ECS_LOG_NAMESPACE_INFO,
        "Finished pre ECS init script!"
    );

}
