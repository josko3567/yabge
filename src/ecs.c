#include <SDL3/SDL_oldnames.h>
#include <stdatomic.h>
#include <string.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <SDL3/SDL_mutex.h>
#include "../module/engine/ecs/ya_ecs.h"
#include "../module/xmva/ya_ecgen_body.h"
#include "../module/common/ya_result.h"
#include "../module/common/ya_errors.h"
#include "../module/common/ya_ll.h"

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
ya_ecs_component_array[YA_ECS_MAX_COMPONENTS_ALLOWED]    = {YA_ECS_COMMON_UNSET_VALUE};

// Initialized from ya_ecs_init() aka. ya_ecs_init_components();
ya_ecs_component_data_t
ya_ecs_component_data_array = nullptr;

SDL_Mutex *ya_ecs_spawning_destoying_rw_lock = nullptr;
static _Atomic ya_ecs_entity_t ya_ecs_entity_component_map_filled = 0;
static _Atomic ya_ecs_entity_t ya_ecs_component_and_component_data_array_filled = 0;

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
    YA_IN struct ya_ecs_component_registry_st i_component_registration,
    YA_OUT ya_ecs_component_index_t *o0_component_index
) {

    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);
    ya_ecs_component_index_t component_index = YA_ECS_COMPONENT_INDEX_UNSET_VALUE;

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

    ya_ecs_entity_component_map[i_entity].component_count = ya_ecs_entity_component_map[i_entity].component_count + 1;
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

    memset(
        (ya_ecs_component_data_array + (component_index * step)),
        0, step
    );

    // Return entity index optionally
    //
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
    YA_IN struct ya_ecs_component_registry_st i_component_registration,
    YA_OUT ya_ecs_component_index_t *o0_component_index
) {
    assert(ya_ecs_is_initialized());
    SDL_LockMutex(ya_ecs_spawning_destoying_rw_lock);
    __auto_type result = ya_ecs_component_spawn_for_entity_no_lock(
        i_entity,
        i_component_registration,
        o0_component_index
    );
    SDL_UnlockMutex(ya_ecs_spawning_destoying_rw_lock);
    return YA_RESULT_APPEND_TRACE(result);
}

[[nodiscard]]
ya_result_t
ya_ecs_entity_spawn(
    YA_IN struct ya_ecs_component_registry_st
        i_component_registrations[YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED],
    YA_IN size_t i_components_count,
    YA_OUT ya_ecs_entity_t *o0_entity
) {
    assert(ya_ecs_is_initialized());

    SDL_LockMutex(ya_ecs_spawning_destoying_rw_lock);

    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    if(
        i_components_count == 0 ||
        i_components_count > YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED
    ) {
        returns = YA_ERR_CODE(
            YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA,
            "Out of bounds",
            "i_components_count was out of bounds "
            "(must be between 0 - YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED)."
        );
        goto on_err;
    }

    ya_ecs_entity_t entity = YA_ECS_ENTITY_UNSET_VALUE;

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
                i_component_registrations[i],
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

    assert(
        i_component_index >= 0 && i_component_index < YA_ECS_MAX_COMPONENTS_ALLOWED
        &&
        ya_ecs_is_initialized()
    );

    ya_ecs_component_index_t
        array_filled         = atomic_load(&ya_ecs_component_and_component_data_array_filled),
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
        ya_ecs_entity_component_map[entity].component_index[indexes_passed] = YA_ECS_COMPONENT_INDEX_UNSET_VALUE;
        indexes_filled++;
    }

    if(deletions != 1) {
        return YA_ERR_CODE_ONLY(
            YA_ECS_ERROR_CODE_DUPLICATE_OR_NO_COMPONENT
        );
    }

    ya_ecs_entity_component_map[entity].component_count--;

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
                ya_ecs_entity_component_map[entity].component_index[i] == last_component_index
            ) {
                ya_ecs_entity_component_map[entity].component_index[i] = i_component_index;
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
            ya_ecs_component_array[i_component_index].global_component_uid.namespace,
            ya_ecs_component_array[last_component_index].global_component_uid.namespace,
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

    assert(ya_ecs_is_initialized());

    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    SDL_LockMutex(ya_ecs_spawning_destoying_rw_lock);

    ya_ecs_entity_t map_filled  = atomic_load(&ya_ecs_entity_component_map_filled);
    ya_ecs_entity_t last_entity = map_filled - 1;

    if(i_entity >= map_filled)
    {
        returns = YA_ERR_CODE(
            YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA,
            "Invalid entity",
            "Entity id (index) was bigger than the filled value."
        );
        goto on_err;
    }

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

/**
 * ECS Spawner and destroyer queue.
 */

struct ya_ll_entity_spawn_queue_data_st {
    struct ya_ecs_component_registry_st
        component_registrations[YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED];
    size_t components_count;
};

YA_LL_DEFINE(entity_destroy_queue, ya_ecs_entity_t)
/// NOTE: The destruction queue is sorted such that (next_node < current_node)
/// w/o duplicates.
///
/// Head is not for deletion and contains `YA_ECS_ENTITY_UNSET_VALUE`.
///
/// Head must be initialized with `ya_ecs_init()`.
struct ya_ll_entity_destroy_queue_st *ya_ecs_entity_destroy_queue = nullptr;

YA_LL_DEFINE(entity_spawn_queue, struct ya_ll_entity_spawn_queue_data_st)
/// NOTE: Head is not up for deletion and must be initialized with `ya_ecs_init()`.
struct ya_ll_entity_spawn_queue_st *ya_ecs_entity_spawn_queue = nullptr;

ya_result_t
ya_ecs_entity_add_to_spawn_list(
    struct ya_ll_entity_spawn_queue_data_st data
) {
    assert(ya_ecs_is_initialized());
    if(ya_ll_entity_spawn_queue_spawn_and_append_after_node(
        ya_ecs_entity_spawn_queue,
        data
    ) == nullptr)
    {
        return YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_ALLOCATION_FAILED);
    }
    return YA_OK;
}

ya_result_t
ya_ecs_entity_add_to_destroy_list(
    ya_ecs_entity_t entity
) {
    assert(ya_ecs_is_initialized());
    struct ya_ll_entity_destroy_queue_st
        *node = YA_LL_NEXT(ya_ecs_entity_destroy_queue),
        *prev = ya_ecs_entity_destroy_queue;

    YA_LL_FOREACH(node, dummy) {
        ya_ecs_entity_t node_entity = YA_LL_DATA(node);
        if(
            node == nullptr ||
            node_entity <= entity
        ) {
            // Duplicate destruction requests are allowed due
            // to the inherit unknown nature of user defined systems.
            if(node_entity == entity)
                return YA_OK;
            ya_ll_entity_destroy_queue_spawn_and_append_after_node(
                prev, entity
            );
            return YA_OK;
        }
        prev = node;
    }

    return YA_OK;

}

ya_result_t
ya_ecs_entity_spawn_on_start_of_frame(
    YA_IN struct ya_ecs_component_registry_st
        i_component_registrations[YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED],
    YA_IN size_t i_components_count
) {
    if(i_components_count > YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED) {
        return YA_ERR_CODE(
            YA_ECS_ERROR_CODE_MAX_COMPONENTS_FOR_ENTITY_REACHED,
            "Too many components",
            "i_components_count was bigger than YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED."
        );
    }
    __auto_type data = (struct ya_ll_entity_spawn_queue_data_st){
        .component_registrations = {0},
        .components_count = i_components_count
    };
    memcpy(
        data.component_registrations,
        i_component_registrations,
        sizeof(struct ya_ecs_component_registry_st) * i_components_count
    );
    ya_result_t result = ya_ecs_entity_add_to_spawn_list(data);
    return YA_RESULT_APPEND_TRACE(result);
}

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
}

/**
 * SYSTEMS
 */




bool
ya_ecs_is_initialized()
{
    return (
        ya_ecs_component_data_array       != nullptr &&
        ya_ecs_spawning_destoying_rw_lock != nullptr &&
        ya_ecs_entity_spawn_queue         != nullptr &&
        ya_ecs_entity_destroy_queue       != nullptr
    );
}

bool
ya_ecs_is_partialy_initialized()
{
    return (
        ya_ecs_component_data_array       != nullptr ||
        ya_ecs_spawning_destoying_rw_lock != nullptr ||
        ya_ecs_entity_spawn_queue         != nullptr ||
        ya_ecs_entity_destroy_queue       != nullptr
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

    if(ya_ecs_entity_spawn_queue == nullptr) {
        return YA_ERR_CODE(
            YA_COMMON_ERROR_CODE_ALLOCATION_FAILED,
            "ya_ecs_entity_destroy_queue was not initialized.",
                "ya_ecs_entity_destroy_queue_spawn_node() returned a nullptr "
                "when attempting to initialize ya_ecs_entity_destroy_queue."
        );
    }


    return YA_OK;
}
