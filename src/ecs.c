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

YA_ECGEN_BODY(
    ecs, ECS,
    MAX_ENTITIES_REACHED,   
        "Entity count reached a size larger than or equal to YA_ECS_MAX_ENTITIES_ALLOWED",
    MAX_COMPONENTS_REACHED, 
        "Component count reached a size larger than or equal to YA_ECS_MAX_COMPONENTS_ALLOWED",
    MAX_COMPONENTS_FOR_ENTITY_REACHED, 
        "Component count for entity reached a size larger than or equal to YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED",
    INVALID_ARGUMENT, 
        "Invalid argument value.",
    UNSET_RESULT, 
        "Result was not set.",
    NO_INITIALIZATION,
        "Attempted to access a value before it was initialized.",
    ALLOCATION_FAILED,
        "Allocation returned a nullptr.",
    UNRESERVE_FAILED,
        "Attempted to unreserve a index but the fill count was 0!",
    DUPLICATE_OR_NO_COMPONENT,
        "Component contained a index to a entity it was not a part of or there were multiple "
        "components within the referenced entity with the same component index."
)

ya_ecs_uid_t
ya_ecs_uid_reserver() 
{
    static _Atomic ya_ecs_uid_t value = 1;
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
ya_ecs_entity_component_map_reserve_index(
    YA_OUT ya_ecs_entity_t *o_entity
) {

    if(o_entity == nullptr)
        return YA_ERR_CODE_ONLY(
            YA_ECS_ERROR_CODE_INVALID_ARGUMENT);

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
ya_ecs_entity_component_map_unreserve_index() {

    ya_ecs_entity_t current_fill = atomic_load(
        &ya_ecs_entity_component_map_filled
    );

    do {
        if (current_fill == 0) 
            return YA_ERR_CODE_ONLY(
                YA_ECS_ERROR_CODE_UNRESERVE_FAILED);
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
ya_ecs_component_and_component_data_array_reserve_index(
    YA_OUT ya_ecs_component_index_t *o_index
) {

    if(o_index == nullptr)
        return YA_ERR_CODE_ONLY(
            YA_ECS_ERROR_CODE_INVALID_ARGUMENT);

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
ya_ecs_component_and_component_data_array_unreserve_index() {

    ya_ecs_component_index_t current_fill = atomic_load(
        &ya_ecs_component_and_component_data_array_filled
    );

    do {
        if (current_fill == 0) 
            return YA_ERR_CODE_ONLY(
                YA_ECS_ERROR_CODE_UNRESERVE_FAILED);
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

    assert(ya_ecs_spawning_destoying_rw_lock != nullptr);

    ya_result_t returns = YA_ERR_CODE_ONLY(YA_ECS_ERROR_CODE_UNSET_RESULT);

    if(
        ya_ecs_component_data_array == nullptr
    ) {
        returns = YA_ERR_CODE(
            YA_ECS_ERROR_CODE_NO_INITIALIZATION,
            "ECS was not initialized",
            "ya_ecs_component_data_array was a nullptr."
        );
        goto on_err;
    }

    ya_ecs_component_index_t component_index = YA_ECS_COMPONENT_INDEX_UNSET_VALUE;

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_component_and_component_data_array_reserve_index(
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

    /// We tie the entity from entity_component_map to the 
    /// component_index from the component_array and
    /// vice versa.

    ya_ecs_entity_component_map[i_entity].component_index[
        ya_ecs_entity_component_map[i_entity].component_count
    ] = component_index;

    ya_ecs_entity_component_map[i_entity].component_count++;
    ya_ecs_component_array[component_index].entity = i_entity;

    // Copy component registration data over. 

    ya_ecs_component_array[component_index].inner_component_uid 
        = i_component_registration.inner_component_registy_uid;

    // Memcpy the global uid:

    memcpy(
        ya_ecs_component_array[component_index].component_uid.namespace,
        i_component_registration.component_registry_uid.namespace,
        YA_ECS_COMPONENT_ID_WORD_BYTES
    );

    memcpy(
        ya_ecs_component_array[component_index].component_uid.name,
        i_component_registration.component_registry_uid.name,
        YA_ECS_COMPONENT_ID_WORD_BYTES
    );

    // Clear component data:

    size_t step = ya_ecs_component_data_max_size(nullptr);

    memset(
        (ya_ecs_component_data_array + (component_index * step)),
        0, step
    );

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
    YA_IN struct ya_ecs_component_registry_st i_component_registration,
    YA_OUT ya_ecs_component_index_t *o0_component_index
) {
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
    
    assert(ya_ecs_spawning_destoying_rw_lock != nullptr);

    ya_result_t returns = YA_ERR_CODE_ONLY(YA_ECS_ERROR_CODE_UNSET_RESULT);

    SDL_LockMutex(ya_ecs_spawning_destoying_rw_lock);

    if(
        i_components_count == 0 ||
        i_components_count > YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED
    ) {
        returns = YA_ERR_CODE_ONLY(YA_ECS_ERROR_CODE_INVALID_ARGUMENT);
        goto on_err;
    }

    ya_ecs_entity_t entity = YA_ECS_ENTITY_UNSET_VALUE;

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_entity_component_map_reserve_index(&entity), 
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

    assert(i_component_index >= 0 && i_component_index < YA_ECS_MAX_COMPONENTS_ALLOWED);

    ya_ecs_component_index_t last_component_index = atomic_load(
        &ya_ecs_component_and_component_data_array_filled
    );
    
    size_t step = ya_ecs_component_data_max_size(nullptr);

    if(
        ya_ecs_component_data_array == nullptr
    ) {
        return YA_ERR_CODE(
            YA_ECS_ERROR_CODE_NO_INITIALIZATION,
            "ECS was not initialized",
            "ya_ecs_component_data_array was a nullptr."
        );
    }

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_component_and_component_data_array_unreserve_index(), 
        result
    ) {
        return YA_RESULT_APPEND_TRACE(result);
    }

    __auto_type entity = ya_ecs_component_array[i_component_index].entity;

    ya_ecs_component_per_entity_index_t 
        indexes_passed = 0, 
        indexes_filled = 0, 
        deletions      = 0;
    printf("!!%d\n", ya_ecs_entity_component_map[entity].component_count);
    for(int i = 0; i < ya_ecs_entity_component_map[entity].component_count; i++) {
        printf("%d, ", ya_ecs_entity_component_map[entity].component_index[i]);
    }
    printf("\n");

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
            printf("Entered delete!\n");
            continue; // Continue if it matched.
        }
        printf("Entered append! ");
        ya_ecs_entity_component_map[entity].component_index[indexes_filled] 
            = ya_ecs_entity_component_map[entity].component_index[indexes_passed];
        printf("%d -> %d \n", indexes_filled, ya_ecs_entity_component_map[entity].component_index[indexes_filled]);
        indexes_filled++;
    }

    /// If a single component only was not deleted.
    printf(
        "index_filled: %hhd, index_passed: %hhd, deleted: %hhd, last_index: %d\n", 
        indexes_filled, indexes_passed, deletions, last_component_index
    );
    
    if(deletions != 1) {
        return YA_ERR_CODE_ONLY(
            YA_ECS_ERROR_CODE_DUPLICATE_OR_NO_COMPONENT
        );
    }
    
    ya_ecs_entity_component_map[entity].component_count--;
    // printf("##%d\n", ya_ecs_entity_component_map[entity].component_count);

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
            ya_ecs_component_array[i_component_index].component_uid.namespace, 
            ya_ecs_component_array[last_component_index].component_uid.namespace,
            YA_ECS_COMPONENT_ID_WORD_BYTES
        );
        
        memcpy(
            ya_ecs_component_array[i_component_index].component_uid.name, 
            ya_ecs_component_array[last_component_index].component_uid.name,
            YA_ECS_COMPONENT_ID_WORD_BYTES
        );
        
        memcpy(
            ya_ecs_component_data_array + (i_component_index*step),
            ya_ecs_component_data_array + (last_component_index*step),
            step
        );  
        // ya_ecs_entity_component_map[entity].component_index
        
    } 

    // Cleanup last index...
    
    ya_ecs_component_array[last_component_index].entity = YA_ECS_ENTITY_UNSET_VALUE;
    ya_ecs_component_array[last_component_index].inner_component_uid = YA_ECS_COMMON_UNSET_VALUE;

    memset(
        ya_ecs_component_array[last_component_index].component_uid.namespace, 
        YA_ECS_COMMON_UNSET_VALUE,
        YA_ECS_COMPONENT_ID_WORD_BYTES
    );

    memset(
        ya_ecs_component_array[last_component_index].component_uid.name, 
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

    assert(ya_ecs_spawning_destoying_rw_lock != nullptr);
    
    ya_result_t returns = YA_ERR_CODE_ONLY(YA_ECS_ERROR_CODE_UNSET_RESULT);

    SDL_LockMutex(ya_ecs_spawning_destoying_rw_lock);

    ya_ecs_entity_t map_filled  = atomic_load(&ya_ecs_entity_component_map_filled);
    ya_ecs_entity_t last_entity = map_filled - 1;
    
    if(i_entity >= map_filled)
    {
        returns = YA_ERR_CODE(
            YA_ECS_ERROR_CODE_INVALID_ARGUMENT,
            "Invalid entity",
            "Entity id (index) was bigger than the filled value."
        );
        goto on_err;
    }

    // for(
    //     ya_ecs_component_per_entity_index_t i = 0;
    //     i < ya_ecs_entity_component_map[i_entity].component_count;
    //     i++
    // ) 
    while(ya_ecs_entity_component_map[i_entity].component_count != 0) {
        printf("%d\n", ya_ecs_entity_component_map[i_entity].component_count);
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
        ya_ecs_entity_component_map_unreserve_index(), 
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


ya_result_t
ya_ecs_init()
{
    ya_ecs_spawning_destoying_rw_lock = SDL_CreateMutex();
    __auto_type size = ya_ecs_component_data_max_size(nullptr);
    size_t allocation_size = YA_ECS_MAX_COMPONENTS_ALLOWED * size;
    ya_ecs_component_data_array = malloc(allocation_size);

    if(ya_ecs_component_data_array == nullptr) {
        return YA_ERR_CODE(
            YA_ECS_ERROR_CODE_ALLOCATION_FAILED,
            "ya_ecs_component_data_array was not initialized.",
            "calloc returned a nullptr when attempting to initialize ya_ecs_component_data_array."
        );
    }

    return YA_OK;
}