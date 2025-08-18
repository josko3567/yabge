#include <SDL3/SDL_stdinc.h>
#include <stdatomic.h>
#include <string.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>

#include <SDL3/SDL_mutex.h>

#include "../module/engine/ecs/ya_ecs.h"
#include "../module/xmva/ya_ecgen_body.h"
#include "../module/common/ya_result.h"
#include "../module/common/ya_errors.h"
#include "../module/common/ya_ll.h"
#include "../module/common/ya_debug.h"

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
ya_ecs_cuid_t
ya_ecs_cuid_reserver()
{
    static _Atomic ya_ecs_cuid_t value = 1;
    return atomic_fetch_add(&value, 1);
}

struct ya_ecs_entity_component_map_st
ya_ecs_entity_component_map[YA_ECS_MAX_ENTITIES_ALLOWED] = {YA_ECS_COMMON_UNSET_VALUE};

struct ya_ecs_component_st
ya_ecs_component_array[YA_ECS_MAX_COMPONENTS_ALLOWED] = {YA_ECS_COMMON_UNSET_VALUE};

// Initialized from ya_ecs_init() aka. ya_ecs_init_components();
ya_ecs_component_data_t
ya_ecs_component_data_array = nullptr;

YA_LL_DEFINE_BODY(system_list, struct ya_ecs_system_st);

struct ya_ll_system_list_st *
ya_ecs_system_levels[YA_ECS_MAX_SYSTEM_LEVELS] = {nullptr};

SDL_Mutex *ya_ecs_spawning_destoying_rw_lock = nullptr;
static _Atomic ya_ecs_entity_t ya_ecs_entity_component_map_filled = 0;
static _Atomic ya_ecs_entity_t ya_ecs_component_and_component_data_array_filled = 0;

struct ya_ll_entity_spawn_queue_data_st {
    struct ya_ecs_component_registry_and_data_ast
        component_registrations_and_data[YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED];
    size_t components_count;
};

YA_LL_DEFINE_FULL(entity_destroy_queue, ya_ecs_entity_t)
/// NOTE: The destruction queue is sorted such that (next_node < current_node)
/// w/o duplicates.
///
/// Head is not for deletion and contains `YA_ECS_ENTITY_UNSET_VALUE`.
///
/// Head must be initialized with `ya_ecs_init()`.
struct ya_ll_entity_destroy_queue_st *ya_ecs_entity_destroy_queue = nullptr;

YA_LL_DEFINE_FULL(entity_spawn_queue, struct ya_ll_entity_spawn_queue_data_st)
/// NOTE: Head is not up for deletion and must be initialized with `ya_ecs_init()`.
struct ya_ll_entity_spawn_queue_st *ya_ecs_entity_spawn_queue = nullptr;

struct ya_ll_component_spawn_queue_data_st {
    ya_ecs_entity_t entity;
    struct ya_ecs_component_registry_and_data_ast
        component_registration_and_data;
};

YA_LL_DEFINE_FULL(component_destroy_queue, ya_ecs_component_index_t)
/// NOTE: The destruction queue is sorted such that (next_node < current_node)
/// w/o duplicates.
///
/// Head is not for deletion and contains `YA_ECS_COMPONENT_UNSET_VALUE`.
///
/// Head must be initialized with `ya_ecs_init()`.
struct ya_ll_component_destroy_queue_st *ya_ecs_component_destroy_queue = nullptr;

YA_LL_DEFINE_FULL(component_spawn_queue, struct ya_ll_component_spawn_queue_data_st)
/// NOTE: Head is not up for deletion and must be initialized with `ya_ecs_init()`.
struct ya_ll_component_spawn_queue_st *ya_ecs_component_spawn_queue = nullptr;

/**
 * ECS Spawner and destroyer queue.
 */

[[nodiscard]]
ya_result_t
ya_ecs_entity_add_to_spawn_list(
    YA_IN struct ya_ll_entity_spawn_queue_data_st i_data
) {
    assert(ya_ecs_is_initialized());
    if(ya_ll_entity_spawn_queue_spawn_and_append_after_node(
        ya_ecs_entity_spawn_queue,
        i_data
    ) == nullptr)
    {
        return YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_ALLOCATION_FAILED);
    }
    return YA_OK;
}

[[nodiscard]]
ya_result_t
ya_ecs_component_add_to_spawn_list(
    YA_IN struct ya_ll_component_spawn_queue_data_st i_data
) {
    assert(ya_ecs_is_initialized());
    if(ya_ll_component_spawn_queue_spawn_and_append_after_node(
        ya_ecs_component_spawn_queue,
        i_data
    ) == nullptr)
    {
        return YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_ALLOCATION_FAILED);
    }
    return YA_OK;
}

[[nodiscard]]
ya_result_t
ya_ecs_entity_add_to_destroy_list(
    YA_IN ya_ecs_entity_t i_entity
) {
    assert(ya_ecs_is_initialized());
    struct ya_ll_entity_destroy_queue_st
        *node = YA_LL_NEXT(ya_ecs_entity_destroy_queue),
        *prev = ya_ecs_entity_destroy_queue;

    YA_LL_FOREACH(node, dummy) {
        ya_ecs_entity_t node_entity = YA_LL_DATA(node);
        if(
            node == nullptr ||
            node_entity <= i_entity
        ) {
            // Duplicate destruction requests are allowed due
            // to the inherit unknown nature of user defined systems.
            if(node_entity == i_entity)
                return YA_OK;
            ya_ll_entity_destroy_queue_spawn_and_append_after_node(
                prev, i_entity
            );
            return YA_OK;
        }
        prev = node;
    }

    return YA_OK;

}

[[nodiscard]]
ya_result_t
ya_ecs_component_add_to_destroy_list(
    YA_IN ya_ecs_component_index_t i_component_index
) {
    assert(ya_ecs_is_initialized());
    struct ya_ll_component_destroy_queue_st
        *node = YA_LL_NEXT(ya_ecs_component_destroy_queue),
        *prev = ya_ecs_component_destroy_queue;

    YA_LL_FOREACH(node, dummy) {
        ya_ecs_component_index_t node_component_index = YA_LL_DATA(node);
        if(
            node == nullptr ||
            node_component_index <= i_component_index
        ) {
            // Duplicate destruction requests are allowed due
            // to the inherit unknown nature of user defined systems.
            if(node_component_index == i_component_index)
                return YA_OK;
            ya_ll_component_destroy_queue_spawn_and_append_after_node(
                prev, i_component_index
            );
            return YA_OK;
        }
        prev = node;
    }

    return YA_OK;

}

[[nodiscard]]
ya_result_t
ya_ecs_component_spawn_for_entity_on_start_of_frame(
    YA_IN ya_ecs_entity_t i_entity,
    YA_IN struct ya_ecs_component_registry_and_data_ast
        i_component_registration_and_data
) {
    if(i_entity < 0 || i_entity > YA_ECS_MAX_ENTITIES_ALLOWED) {
        return YA_ERR_CODE_FORMAT(
            YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA,
            "i_entity out of bounds",
            "i_entity should be between 0 & YA_ECS_MAX_ENTITIES_ALLOWED, i_entity was %" PRId64,
            (int64_t)i_entity
        );
    }
    __auto_type queue_data = (struct ya_ll_component_spawn_queue_data_st){
        .component_registration_and_data = i_component_registration_and_data,
        .entity = i_entity
    };
    queue_data.component_registration_and_data.data = malloc(
        i_component_registration_and_data.registration.data_size
    );
    if(queue_data.component_registration_and_data.data == nullptr) {
        return YA_ERR_CODE_ONLY(
            YA_COMMON_ERROR_CODE_ALLOCATION_FAILED
        );
    }
    memcpy(
        queue_data.component_registration_and_data.data,
        i_component_registration_and_data.data,
        i_component_registration_and_data.registration.data_size
    );
    ya_result_t result = ya_ecs_component_add_to_spawn_list(queue_data);
    return YA_RESULT_APPEND_TRACE(result);
}

[[nodiscard]]
ya_result_t
ya_ecs_entity_spawn_on_start_of_frame(
    YA_IN struct ya_ecs_component_registry_and_data_ast
        i_component_registrations_and_data[YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED],
    YA_IN size_t i_components_count
) {
    if(i_components_count > YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED) {
        return YA_ERR_CODE(
            YA_ECS_ERROR_CODE_MAX_COMPONENTS_FOR_ENTITY_REACHED,
            "Too many components",
            "i_components_count was bigger than YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED."
        );
    }
    __auto_type queue_data = (struct ya_ll_entity_spawn_queue_data_st){
        .component_registrations_and_data = {0},
        .components_count = i_components_count
    };
    memcpy(
        queue_data.component_registrations_and_data,
        i_component_registrations_and_data,
        sizeof(struct ya_ecs_component_registry_and_data_ast) * i_components_count
    );
    for(
        ya_ecs_component_per_entity_index_t i = 0;
        i < YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED;
        i++
    ) {
        queue_data.component_registrations_and_data[i].data = malloc(
            i_component_registrations_and_data[i].registration.data_size
        );
        if(queue_data.component_registrations_and_data[i].data == nullptr) {
            return YA_ERR_CODE_ONLY(
                YA_COMMON_ERROR_CODE_ALLOCATION_FAILED
            );
        }
        memcpy(
            queue_data.component_registrations_and_data[i].data,
            i_component_registrations_and_data[i].data,
            i_component_registrations_and_data[i].registration.data_size
        );
    }
    ya_result_t result = ya_ecs_entity_add_to_spawn_list(queue_data);
    return YA_RESULT_APPEND_TRACE(result);
}

[[nodiscard]]
ya_result_t
ya_ecs_component_destroy_for_entity_on_start_of_frame(
    YA_IN ya_ecs_component_index_t i_entity
) {
    ya_ecs_entity_t entity_array_filled = atomic_load(
        &ya_ecs_entity_component_map_filled
    );
    if(i_entity < 0 || i_entity >= entity_array_filled) {
        return YA_ERR_CODE(
            YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA,
            "i_entity was not within bounds",
            "i_entity was either less than 0 or bigger than or equal to ya_ecs_entity_component_map_filled"
        );
    }
    ya_result_t result = ya_ecs_entity_add_to_destroy_list(i_entity);
    return YA_RESULT_APPEND_TRACE(result);
}

[[nodiscard]]
ya_result_t
ya_ecs_entity_destroy_on_start_of_frame(
    YA_IN ya_ecs_entity_t i_entity
) {
    ya_ecs_entity_t entity_array_filled = atomic_load(
        &ya_ecs_entity_component_map_filled
    );
    if(i_entity < 0 || i_entity >= entity_array_filled) {
        return YA_ERR_CODE(
            YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA,
            "i_entity was not within bounds",
            "i_entity was either less than 0 or bigger than or equal to ya_ecs_entity_component_map_filled"
        );
    }
    ya_result_t result = ya_ecs_entity_add_to_destroy_list(i_entity);
    return YA_RESULT_APPEND_TRACE(result);
}`

/*** The actual destructors and spawners. */

[[nodiscard]]
ya_result_t
ya_ecs_entity_component_map_aquire_index(
    YA_OUT ya_ecs_entity_t *o_entity
) {
    if(o_entity == nullptr)
        return YA_ERR_CODE_ONLY(
            YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA);

    ya_ecs_entity_t current_fill = atomic_load(
        &ya_ecs_entity_component_map_filled
    );

    do {
        if (current_fill >= YA_ECS_MAX_ENTITIES_ALLOWED)
            return YA_ERR_CODE_ONLY(
                YA_ECS_ERROR_CODE_MAX_ENTITIES_REACHED);
    } while (
        !atomic_compare_exchange_weak(
            &ya_ecs_entity_component_map_filled,
            &current_fill,
            current_fill + 1
        )
    );

    *o_entity = current_fill; // -1 cuz its a index

    return YA_OK;
}

[[nodiscard]]
ya_result_t
ya_ecs_entity_component_map_release_index() {

    ya_ecs_entity_t current_fill = atomic_load(
        &ya_ecs_entity_component_map_filled
    );

    do {
        if (current_fill == 0)
            return YA_ERR_CODE_ONLY(
                YA_ECS_ERROR_CODE_EXCESS_INDEX_RELEASES);
    } while (
        !atomic_compare_exchange_weak(
            &ya_ecs_entity_component_map_filled,
            &current_fill,
            current_fill - 1
        )
    );

    return YA_OK;
}

[[nodiscard]]
ya_result_t
ya_ecs_component_and_component_data_array_aquire_index(
    YA_OUT ya_ecs_component_index_t *o_index
) {

    if(o_index == nullptr)
        return YA_ERR_CODE_ONLY(
            YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA);

    ya_ecs_component_index_t current = atomic_load(
        &ya_ecs_component_and_component_data_array_filled
    );

    do {
        if (current >= YA_ECS_MAX_COMPONENTS_ALLOWED)
            return YA_ERR_CODE_ONLY(
                YA_ECS_ERROR_CODE_MAX_ENTITIES_REACHED);
    } while (
        !atomic_compare_exchange_weak(
            &ya_ecs_component_and_component_data_array_filled,
            &current,
            current + 1
        )
    );

    *o_index = current;

    return YA_OK;
}

[[nodiscard]]
ya_result_t
ya_ecs_component_and_component_data_array_release_index() {

    ya_ecs_component_index_t current_fill = atomic_load(
        &ya_ecs_component_and_component_data_array_filled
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

    return YA_OK;
}

[[nodiscard]]
ya_result_t
ya_ecs_component_spawn_for_entity_no_lock(
    YA_IN ya_ecs_entity_t i_entity,
    YA_IN struct ya_ecs_component_registry_and_data_ast
        i_component_registration_and_data,
    YA_OUT ya_ecs_component_index_t *o0_component_index
) {

    YA_DEBUG_ASSERT(
        i_entity >= 0 &&
        i_entity < YA_ECS_MAX_ENTITIES_ALLOWED
    ) {
        return YA_ERR_CODE_FORMAT(
            YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA,
            "i_entity out of bounds",
            "i_entity should be between 0 & YA_ECS_MAX_ENTITIES_ALLOWED, i_entity was %" PRId64,
            (int64_t)i_entity
        );
    }

    ya_result_t
        returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);
    ya_ecs_component_index_t
        component_index = YA_ECS_COMPONENT_INDEX_UNSET_VALUE;

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_component_and_component_data_array_aquire_index(
            &component_index
        ),
        result
    ) {
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    if(ya_ecs_entity_component_map[i_entity].component_count
        >= YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED
    ) {
        returns = YA_ERR_CODE_ONLY(
            YA_ECS_ERROR_CODE_MAX_COMPONENTS_FOR_ENTITY_REACHED);
        goto on_err;
    }

    // We tie the entity from entity_component_map to the
    // component_index from the component_array and
    // vice versa.

    ya_ecs_entity_component_map[i_entity].component_index[
        ya_ecs_entity_component_map[i_entity].component_count
    ] = component_index;

    ya_ecs_entity_component_map[i_entity].component_count += 1;

    ya_ecs_component_array[component_index].entity = i_entity;

    // Copy component registration data over.

    ya_ecs_component_array[component_index].inner_component_uid
        = i_component_registration.inner_component_uid;

    // Memcpy the global uid:

    memcpy(
        ya_ecs_component_array[component_index].global_component_uid.namespace,
        i_component_registration.global_component_uid.namespace,
        YA_ECS_COMPONENT_ID_WORD_BYTES
    );

    memcpy(
        ya_ecs_component_array[component_index].global_component_uid.name,
        i_component_registration.global_component_uid.name,
        YA_ECS_COMPONENT_ID_WORD_BYTES
    );

    // Clear component data:

    size_t step = ya_ecs_component_data_max_size(nullptr);

    if(i_data == nullptr)
    {
        memset(
            (ya_ecs_component_data_array + (component_index * step)),
            YA_ECS_COMMON_UNSET_VALUE,
            i_component_registration.data_size
        );
    }
    else
    {
        memcpy(
            (ya_ecs_component_data_array + (component_index * step)),
            i_data,
            i_component_registration.data_size
        );
    }

    // Return entity index optionally
    if(o0_component_index != nullptr)
        *o0_component_index = component_index;

    return YA_OK;

on_err:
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
    assert(ya_ecs_is_initialized());
    SDL_LockMutex(ya_ecs_spawning_destoying_rw_lock);
    __auto_type result = ya_ecs_component_spawn_for_entity_no_lock(
        i_entity,
        i_component_registration_and_data,
        o0_component_index
    );
    SDL_UnlockMutex(ya_ecs_spawning_destoying_rw_lock);
    return YA_RESULT_APPEND_TRACE(result);
}

[[nodiscard]]
ya_result_t
ya_ecs_entity_spawn(
    YA_IN struct ya_ecs_component_registry_and_data_ast
        i_component_registration_and_data[YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED],
    YA_IN size_t i_components_count,
    YA_OUT ya_ecs_entity_t *o0_entity
) {

    YA_DEBUG_ASSERT(ya_ecs_is_initialized()) {
        return YA_ERR_CODE_ONLY(YA_ECS_ERROR_CODE_ECS_UNINITIALIZED);
    }

    YA_DEBUG_ASSERT(
        i_components_count >  0 &&
        i_components_count <= YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED
    ) {
        return YA_ERR_CODE(
            YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA,
            "Out of bounds",
            "i_components_count was out of bounds "
            "(must be between 0 - YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED)."
        );
    }

    ya_result_t returns = YA_ERR_CODE_ONLY(
        YA_COMMON_ERROR_CODE_UNKNOWN);
    ya_ecs_entity_t entity  = YA_ECS_ENTITY_UNSET_VALUE;

    SDL_LockMutex(ya_ecs_spawning_destoying_rw_lock);

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_entity_component_map_aquire_index(&entity),
        result
    ) {
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    for(size_t i = 0; i < i_components_count; i++)
    {
        YA_RESULT_ON_ERR_EXT(
            ya_ecs_component_spawn_for_entity_no_lock(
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
    return YA_OK;

on_err:
    SDL_UnlockMutex(ya_ecs_spawning_destoying_rw_lock);
    return returns;
}

[[nodiscard]]
ya_result_t
ya_ecs_component_destroy_no_lock(
    ya_ecs_component_index_t i_component_index
) {

    YA_DEBUG_ASSERT(ya_ecs_is_initialized()) {
        return YA_ERR_CODE_ONLY(YA_ECS_ERROR_CODE_ECS_UNINITIALIZED);
    }

    YA_DEBUG_ASSERT(
        i_component_index >= 0 &&
        i_component_index < YA_ECS_MAX_COMPONENTS_ALLOWED
    ) {
        return YA_ERR_CODE(
            YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA,
            "Out of bounds",
            "i_components_count was out of bounds "
            "(must be between 0 - YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED)."
        );
    }

    ya_ecs_component_index_t
        array_filled = atomic_load(
            &ya_ecs_component_and_component_data_array_filled
        ),
        last_component_index = array_filled - 1;
    size_t
        step = ya_ecs_component_data_max_size(nullptr);

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_component_and_component_data_array_release_index(),
        result
    ) {
        return YA_RESULT_APPEND_TRACE(result);
    }

    __auto_type entity = ya_ecs_component_array[i_component_index].entity;

    ya_ecs_component_per_entity_index_t
        indexes_passed = 0,
        indexes_filled = 0,
        deletions      = 0;

    for(
        ;
        indexes_passed < ya_ecs_entity_component_map[entity].component_count;
        indexes_passed++
    ) {
        if(
            ya_ecs_entity_component_map[entity].component_index[indexes_passed]
                == i_component_index
        ) {
            ya_ecs_entity_component_map[entity].component_index[indexes_filled]
                = YA_ECS_COMMON_UNSET_VALUE;
            deletions++;
            continue; // Continue if it matched.
        }
        ya_ecs_entity_component_map[entity].component_index[indexes_filled]
            = ya_ecs_entity_component_map[entity].component_index[indexes_passed];

        ya_ecs_entity_component_map[entity].component_index[indexes_passed]
            = YA_ECS_COMPONENT_INDEX_UNSET_VALUE;

        indexes_filled++;
    }

    if(deletions != 1) {
        return YA_ERR_CODE_FORMAT(
            YA_ECS_ERROR_CODE_DUPLICATE_OR_NO_COMPONENT,
            "More or 0 deletions",
                "Deleted %d components of the same type.",
                deletions
        );
    }

    ya_ecs_entity_component_map[entity].component_count -= 1;

    /// We destroy all entities with no componentes, since we can't query for them
    /// unless they are destroyed here they will just be extra unused memory.
    if (ya_ecs_entity_component_map[entity].component_count == 0) {
        YA_RESULT_ON_ERR_EXT(
            ya_ecs_entity_destroy_on_start_of_frame(entity),
            result
        ) {
            return YA_RESULT_APPEND_TRACE(result);
        }
    }

    // Copy over the last index...
    if(i_component_index != last_component_index) {

        __auto_type entity = ya_ecs_component_array[last_component_index].entity;

        bool updated = false;
        for(
            ya_ecs_component_per_entity_index_t i = 0;
            i < ya_ecs_entity_component_map[entity].component_count;
            i++
        ) {
            if(
                ya_ecs_entity_component_map[entity].component_index[i]
                    == last_component_index
            ) {
                ya_ecs_entity_component_map[entity].component_index[i]
                    = i_component_index;
                updated = true;
                break;
            }
        }

        if(updated != true) {
            return YA_ERR(
                "Component not found",
                "Last component in the array was not contained in its entity!"
            );
        }

        ya_ecs_component_array[i_component_index].entity
            = ya_ecs_component_array[last_component_index].entity;

        ya_ecs_component_array[i_component_index].inner_component_uid
            = ya_ecs_component_array[last_component_index].inner_component_uid ;

        memcpy(
            ya_ecs_component_array[i_component_index]
                .global_component_uid.namespace,
            ya_ecs_component_array[last_component_index]
                .global_component_uid.namespace,
            YA_ECS_COMPONENT_ID_WORD_BYTES
        );

        memcpy(
            ya_ecs_component_array[i_component_index].global_component_uid.name,
            ya_ecs_component_array[last_component_index].global_component_uid.name,
            YA_ECS_COMPONENT_ID_WORD_BYTES
        );

        memcpy(
            ya_ecs_component_data_array + (i_component_index*step),
            ya_ecs_component_data_array + (last_component_index*step),
            step
        );
    }

    // Cleanup last index...

    ya_ecs_component_array[last_component_index].entity = YA_ECS_ENTITY_UNSET_VALUE;
    ya_ecs_component_array[last_component_index].inner_component_uid = YA_ECS_COMMON_UNSET_VALUE;

    memset(
        ya_ecs_component_array[last_component_index].global_component_uid.namespace,
        YA_ECS_COMMON_UNSET_VALUE,
        YA_ECS_COMPONENT_ID_WORD_BYTES
    );

    memset(
        ya_ecs_component_array[last_component_index].global_component_uid.name,
        YA_ECS_COMMON_UNSET_VALUE,
        YA_ECS_COMPONENT_ID_WORD_BYTES
    );

    memset(
        ya_ecs_component_data_array + (last_component_index*step),
        YA_ECS_COMMON_UNSET_VALUE,
        step
    );

    return YA_OK;
}


[[nodiscard]]
ya_result_t
ya_ecs_component_destroy(
    ya_ecs_component_index_t i_component_index
) {
    SDL_LockMutex(ya_ecs_spawning_destoying_rw_lock);
    __auto_type result = ya_ecs_component_destroy_no_lock(i_component_index);
    SDL_UnlockMutex(ya_ecs_spawning_destoying_rw_lock);
    return YA_RESULT_APPEND_TRACE(result);
}

[[nodiscard]]
ya_result_t
ya_ecs_entity_destroy(
    ya_ecs_entity_t i_entity
) {

    YA_DEBUG_ASSERT(ya_ecs_is_initialized()) {
        return YA_ERR_CODE_ONLY(YA_ECS_ERROR_CODE_ECS_UNINITIALIZED);
    }

    ya_result_t
        returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    ya_ecs_entity_t
        map_filled  = atomic_load(&ya_ecs_entity_component_map_filled),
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

    while(ya_ecs_entity_component_map[i_entity].component_count != 0) {
        YA_RESULT_ON_ERR_EXT(
            ya_ecs_component_destroy_no_lock(
                ya_ecs_entity_component_map[i_entity].component_index[0]
            ),
            result
        ) {
            returns = YA_RESULT_APPEND_TRACE(result);
            goto on_err;
        }
    }

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_entity_component_map_release_index(),
        result
    ) {
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    if(i_entity != last_entity) {

        // Since memset arguments are __restrict the if statment isn't optional.
        ya_ecs_entity_component_map[i_entity].component_count
            = ya_ecs_entity_component_map[last_entity].component_count;

        memcpy(
            ya_ecs_entity_component_map[i_entity].component_index,
            ya_ecs_entity_component_map[last_entity].component_index,
            sizeof(ya_ecs_entity_component_map[i_entity].component_index)
        );

        for(
            ya_ecs_component_per_entity_index_t i = 0;
            i < ya_ecs_entity_component_map[i_entity].component_count;
            i++
        ) {
            ya_ecs_component_array[
                ya_ecs_entity_component_map[i_entity].component_index[i]
            ].entity = i_entity;
        }
    }

    ya_ecs_entity_component_map[last_entity].component_count
        = YA_ECS_COMMON_UNSET_VALUE;

    memset(
        ya_ecs_entity_component_map[last_entity].component_index,
        YA_ECS_COMMON_UNSET_VALUE,
        sizeof(ya_ecs_entity_component_map[last_entity].component_index)
    );

    SDL_UnlockMutex(ya_ecs_spawning_destoying_rw_lock);
    return YA_OK;

on_err:
    SDL_UnlockMutex(ya_ecs_spawning_destoying_rw_lock);
    return returns;
}

/***
 * System, system list, etc...
 ***/

ya_ecs_true_system_level_index_t
ya_ecs_user_to_true_system_level_index(
    ya_ecs_user_system_level_index_t index
) {
    assert(
        index < YA_ECS_MAX_USER_DEFINED_SYSTEM_LEVELS
    );
    return YA_ECS_SYSTEM_INDEX_OFFSET + index;
}

ya_ecs_true_system_level_index_t
ya_ecs_relative_to_true_system_level_index(
    ya_ecs_system_level_index_t index
) {
    assert(
        index >= -YA_ECS_MAX_ENGINE_DEFINED_SYSTEM_LEVELS &&
        index <   YA_ECS_MAX_USER_DEFINED_SYSTEM_LEVELS
    );
    return index < 0 ?
        (-index) - 1 :
        ya_ecs_user_to_true_system_level_index(index);
}

bool
ya_ecs_is_initialized()
{

    return (
        ya_ecs_component_data_array       != nullptr &&
        ya_ecs_spawning_destoying_rw_lock != nullptr &&
        ya_ecs_entity_spawn_queue         != nullptr &&
        ya_ecs_entity_destroy_queue       != nullptr &&
        ({
            ya_ecs_true_system_level_index_t ya_ecs_levels_initialized = 0;
            for(
                ya_ecs_true_system_level_index_t i = 0;
                i < YA_ECS_MAX_SYSTEM_LEVELS; i++,
                ya_ecs_system_levels[i] == nullptr ? ya_ecs_levels_initialized++ : 0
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
        ya_ecs_entity_spawn_queue         != nullptr ||
        ya_ecs_entity_destroy_queue       != nullptr ||
        ({
            ya_ecs_true_system_level_index_t ya_ecs_levels_initialized = 0;
            for(
                ya_ecs_true_system_level_index_t i = 0;
                i < YA_ECS_MAX_SYSTEM_LEVELS; i++,
                ya_ecs_system_levels[i] == nullptr ? ya_ecs_levels_initialized++ : 0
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

    ya_ecs_entity_spawn_queue = ya_ll_entity_spawn_queue_spawn_node((struct ya_ll_entity_spawn_queue_data_st){0});

    if(ya_ecs_entity_spawn_queue == nullptr) {
        return YA_ERR_CODE(
            YA_COMMON_ERROR_CODE_ALLOCATION_FAILED,
            "ya_ecs_entity_spawn_queue was not initialized.",
                "ya_ll_entity_spawn_queue_spawn_node() returned a nullptr "
                "when attempting to initialize ya_ecs_entity_spawn_queue."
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

    ya_ecs_component_spawn_queue = ya_ll_component_spawn_queue_spawn_node((struct ya_ll_component_spawn_queue_data_st){0});

    if(ya_ecs_component_spawn_queue == nullptr) {
        return YA_ERR_CODE(
            YA_COMMON_ERROR_CODE_ALLOCATION_FAILED,
            "ya_ecs_component_spawn_queue was not initialized.",
                "ya_ll_component_spawn_queue_spawn_node() returned a nullptr "
                "when attempting to initialize ya_ecs_component_spawn_queue."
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
        ya_ecs_system_level_index_t i = -YA_ECS_MAX_ENGINE_DEFINED_SYSTEM_LEVELS;
        i < YA_ECS_MAX_USER_DEFINED_SYSTEM_LEVELS;
        i++
    ) {

        __auto_type index = ya_ecs_relative_to_true_system_level_index(i);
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


    return YA_OK;
}
