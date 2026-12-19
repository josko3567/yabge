/*** clib */
#include <stdatomic.h>

/*** SDL3 */
#include <SDL3/SDL_timer.h>

/*** In engine */
#include "../module/common/ya_debug.h"
#include "../module/common/ya_log.h"
#include "../module/xmva/ya_ecgen_body.h"
#include "../module/engine/ecs/ya_query.h"
#include "../module/engine/ecs/ya_ecs.h"

YA_ECGEN_BODY(
    query, QUERY,
    QUERY_YIELDED_NO_MATCHES,
        "A query of any kind has yielded no matches for the query parameters.",
    STATE_DOES_NOT_EXIST,
        "State was not found.",
    STATE_IS_OF_WRONG_TYPE,
        "State queried for is not the suggested type."
)

YA_LL_DEFINE_BODY(
    entities_found, ya_ecs_entity_t);

bool
ya_query_component_in_entity_exists(
    YA_IN ya_ecs_entity_t i_entity,
    YA_IN struct ya_ecs_component_registration_st
        i_component_registration
) {
    struct ya_ecs_entity_entry_st entity_entry
        = ya_ecs_entity_array[i_entity];
    for(ya_ecs_component_per_entity_index_t i = 0; i < entity_entry.component_count; i++)
    {
        struct ya_ecs_component_entry_st component = ya_ecs_component_array[entity_entry.component_index[i]];
        if(
            component.type_uid == i_component_registration.type_uid &&
            component.flags.destroyed != true
        ) return true;
    }
    return false;
}

[[nodiscard]]
ya_result_t
ya_query_component_in_entity(
    YA_IN ya_ecs_entity_t i_entity,
    YA_IN struct ya_ecs_component_registration_st
        i_component_registration,
    YA_OUT ya_ecs_component_per_entity_index_t
        *o0_component_per_entity_index
) {
    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    YA_DEBUG_ASSERT(
        o0_component_per_entity_index != nullptr
    ) {
        returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA);
        goto on_err;
    }

    struct ya_ecs_entity_entry_st
        entity_entry = ya_ecs_entity_array[i_entity];

    for(ya_ecs_component_per_entity_index_t i = 0; i < entity_entry.component_count; i++)
    {
        struct ya_ecs_component_entry_st
            component = ya_ecs_component_array[entity_entry.component_index[i]];

        if(
            component.type_uid == i_component_registration.type_uid &&
            component.flags.destroyed != true
        ) {
            *o0_component_per_entity_index = i;
            return YA_OK;
        }
    }

    returns = YA_ERR_CODE_ONLY(YA_QUERY_ERROR_CODE_QUERY_YIELDED_NO_MATCHES);
on_err:
    return returns;

}

[[nodiscard]]
ya_result_t
ya_query_state(
    YA_IN struct ya_ecs_state_st i_state,
    YA_OUT ya_ecs_state_index_t *o_state_index
) {

    YA_DEBUG_ASSERT(
        ya_ecs_is_initialized()
    ) {
        return YA_ERR_CODE_ONLY(YA_ECS_ERROR_CODE_ECS_UNINITIALIZED);
    }

    YA_DEBUG_ASSERT(
        o_state_index != nullptr
    ) {
        return YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA);
    }

    for(
        ya_ecs_state_index_t i = 0;
        i < YA_ECS_MAX_STATES_ALLOWED;
        i++
    ) {
        if(
            ya_ecs_state_array[i].type_uid ==
                i_state.type_uid
        ) {
            *o_state_index = i;
            return YA_OK;
        }
    }

    return YA_ERR_CODE_ONLY(YA_QUERY_ERROR_CODE_STATE_DOES_NOT_EXIST);
}

[[nodiscard]]
ya_result_t
ya_query_state_load_i64(
    YA_IN struct ya_ecs_state_st i_state,
    YA_OUT ya_ecs_state_value_i64_t *o_i64
) {

    ya_result_t
        returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    YA_LOG(
        YA_QUERY_LOG_NAMESPACE_TRACE,
            "Loading i64 state of type_uid: %lld",
                (int64_t)i_state.type_uid);

    YA_DEBUG_ASSERT(o_i64 != nullptr)
    {
        returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);
        goto on_err;
    }

    ya_ecs_state_index_t index = 0;

    YA_RESULT_ON_ERR_EXT(
        ya_query_state(i_state, &index),
        result
    ) {
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    union ya_ecs_state_value_un
        value = atomic_load(&(ya_ecs_state_array[index].value));

    YA_DEBUG_ASSERT(ya_ecs_state_array[index].type == YA_ECS_STATE_TYPE_I64)
    {
        returns = YA_ERR_CODE_ONLY(YA_QUERY_ERROR_CODE_STATE_IS_OF_WRONG_TYPE);
        goto on_err;
    }

    YA_LOG(
        YA_QUERY_LOG_NAMESPACE_TRACE,
            "Loaded i64 state with type_uid: %lld, value is `%lld`!",
                (int64_t)i_state.type_uid, value.i64);

    *o_i64 = value.i64;
    return YA_OK;

on_err:
    YA_LOG(
        YA_QUERY_LOG_NAMESPACE_TRACE,
            "Failed to load i64 state with type_uid: %lld!",
                (int64_t)i_state.type_uid);
    return returns;
}

[[nodiscard]]
ya_result_t
ya_query_state_save_i64(
    YA_IN struct ya_ecs_state_st i_state,
    YA_IN ya_ecs_state_value_i64_t i_i64
) {

    ya_result_t
        returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);
    ya_ecs_state_index_t index = 0;

    YA_LOG(
        YA_QUERY_LOG_NAMESPACE_TRACE,
            "Attempting to change i64 state of type_uid: `%lld` into new value `%lld`.",
                (int64_t)i_state.type_uid, i_i64);

    YA_RESULT_ON_ERR_EXT(
        ya_query_state(i_state, &index),
        result
    ) {
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    YA_DEBUG_ASSERT(ya_ecs_state_array[index].type == YA_ECS_STATE_TYPE_I64)
    {
        returns = YA_ERR_CODE_ONLY(YA_QUERY_ERROR_CODE_STATE_IS_OF_WRONG_TYPE);
        goto on_err;
    }

    _Atomic union ya_ecs_state_value_un
        *value = &(ya_ecs_state_array[index].value);

    union ya_ecs_state_value_un
        desired  = (union ya_ecs_state_value_un){.i64 = i_i64},
        expected = atomic_load(value);

    while (
        !atomic_compare_exchange_weak(
            value,
            &expected,
            desired
        )
    );

   YA_LOG(
       YA_QUERY_LOG_NAMESPACE_TRACE,
           "Successfully changed value of state with type_uid: `%lld` to `%lld`!",
               (int64_t)i_state.type_uid, desired.i64);

    return YA_OK;

on_err:
    YA_LOG(
        YA_QUERY_LOG_NAMESPACE_ERROR,
            "Failed to changed value of state with type_uid: `%lld`.",
                (int64_t)i_state.type_uid);
    return returns;
}


[[nodiscard]]
ya_result_t
ya_query_state_load_f64(
    YA_IN struct ya_ecs_state_st i_state,
    YA_OUT ya_ecs_state_value_f64_t *o_f64
) {
    ya_result_t
        returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    YA_LOG(
        YA_QUERY_LOG_NAMESPACE_TRACE,
            "Loading f64 state of type_uid: %lld",
                (int64_t)i_state.type_uid);

    YA_DEBUG_ASSERT(o_f64 != nullptr)
    {
        returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);
        goto on_err;
    }

    ya_ecs_state_index_t index = 0;

    YA_RESULT_ON_ERR_EXT(
        ya_query_state(i_state, &index),
        result
    ) {
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    union ya_ecs_state_value_un value = atomic_load(&(ya_ecs_state_array[index].value));

    YA_DEBUG_ASSERT(ya_ecs_state_array[index].type == YA_ECS_STATE_TYPE_F64)
    {
        returns = YA_ERR_CODE_ONLY(YA_QUERY_ERROR_CODE_STATE_IS_OF_WRONG_TYPE);
        goto on_err;
    }

    YA_LOG(
        YA_QUERY_LOG_NAMESPACE_TRACE,
            "Loaded f64 state with type_uid: %lld, value is `%lf`!",
                (int64_t)i_state.type_uid, value.f64);

    *o_f64 = value.f64;
    return YA_OK;

on_err:
    YA_LOG(
        YA_QUERY_LOG_NAMESPACE_TRACE,
            "Failed to load f64 state with type_uid: %lld!",
                (int64_t)i_state.type_uid);
    return returns;
}

[[nodiscard]]
ya_result_t
ya_query_state_save_f64(
    YA_IN struct ya_ecs_state_st i_state,
    YA_IN ya_ecs_state_value_f64_t i_f64
) {

    ya_result_t
        returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);
    ya_ecs_state_index_t index = 0;

    YA_LOG(
        YA_QUERY_LOG_NAMESPACE_TRACE,
            "Attempting to change f64 state of type_uid: `%lld` into new value `%lf`.",
                (int64_t)i_state.type_uid, i_f64);

    YA_RESULT_ON_ERR_EXT(
        ya_query_state(i_state, &index),
        result
    ) {
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    YA_DEBUG_ASSERT(ya_ecs_state_array[index].type == YA_ECS_STATE_TYPE_F64)
    {
        returns = YA_ERR_CODE_ONLY(YA_QUERY_ERROR_CODE_STATE_IS_OF_WRONG_TYPE);
        goto on_err;
    }

    _Atomic union ya_ecs_state_value_un
        *value = &(ya_ecs_state_array[index].value);

    union ya_ecs_state_value_un
        desired  = (union ya_ecs_state_value_un){.f64 = i_f64},
        expected = atomic_load(value);

   while (
        !atomic_compare_exchange_weak(
            value,
            &expected,
            desired
        )
    );

    YA_LOG(
        YA_QUERY_LOG_NAMESPACE_TRACE,
            "Successfully changed value of state with type_uid: `%lld` to `%lf`!",
                (int64_t)i_state.type_uid, desired.f64);

    return YA_OK;

on_err:

    YA_LOG(
        YA_QUERY_LOG_NAMESPACE_ERROR,
            "Failed to changed value of state with type_uid: `%lld`.",
                (int64_t)i_state.type_uid);
    return returns;
}
