#pragma once
#include "ya_ecs.h"
#include "../../common/ya_errors.h"
#include "../../common/ya_result.h"
#include "../../xmva/ya_ecgen_template.h"

YA_ECGEN_TEMPLATE(
    query, QUERY,
    QUERY_YIELDED_NO_MATCHES,
    STATE_DOES_NOT_EXIST,
    STATE_IS_OF_WRONG_TYPE
)

#define YA_QUERY_LOG_NAMESPACE_INFO    "YA_QUERY_INFO"
#define YA_QUERY_LOG_NAMESPACE_ERROR   "YA_QUERY_ERROR"
#define YA_QUERY_LOG_NAMESPACE_WARNING "YA_QUERY_WARNING"
#define YA_QUERY_LOG_NAMESPACE_TRACE   "YA_QUERY_TRACE"

/// I was thinking on how to query data but have the syntax not
/// be a complete shithole AND very importantly have it be compatible
/// with Lua aka. not have it be a macro. But then i thought,
/// since we can't really port everything from C to Lua, i decided
/// to create this.
///
/// Very simply put, in C this will work like this:
/// ```
/// YA_ECS_QUERY_ENTITY(
///     entity,
///     (
///         ya_ecs_entity_contains_component(entity, component1) &&
///         !ya_ecs_entity_contains_component(entity, component2)
///     ),
///     list_of_entities
/// );
/// Logic here...
/// ```
///
/// But in Lua, you'll just have to do this.
/// ```
/// for(int entity = 0; entity < entity_array_filled; entity++)
/// {
///     if(
///         ya_ecs_entity_contains_component(entity, component1) &&
///         !ya_ecs_entity_contains_component(entity, component2)
///     ) {
///         Logic here...
///     }
///
/// }
/// ```
/// This is literaly the best way to do this without making it needlessly complex.
bool
ya_query_component_in_entity_exists(
    YA_IN ya_ecs_entity_t i_entity,
    YA_IN struct ya_ecs_component_registration_st
        i_component_registration
);

[[nodiscard]]
ya_result_t
ya_query_component_in_entity(
    YA_IN ya_ecs_entity_t i_entity,
    YA_IN struct ya_ecs_component_registration_st
        i_component_registration,
    YA_OUT ya_ecs_component_per_entity_index_t
        *o0_component_per_entity_index
);

YA_LL_DEFINE_TEMPLATE(
    entities_found, ya_ecs_entity_t);

/// Ugly code to make sexy code
#define YA_QUERY_ENTITY( \
    __VAR_entity, \
    __EXPR_lambda__CAN_USE__entity, \
    __io_entities_found_head \
) \
    ({ \
        ya_result_t result = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN); \
        \
        YA_DEBUG_ASSERT(__io_entities_found_head != nullptr) \
        { \
            result = YA_ERR_CODE( \
                YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA, \
                "__io_entities_found_head invalid", \
                    "__io_entities_found_head should contain a valid pointer to a " \
                    "ya_ll_entities_found_list_st where found entities will be added." \
            ); \
            goto to_exit; \
        } \
        \
        YA_DEBUG_ASSERT(ya_ecs_is_initialized()) \
        { \
            result = YA_ERR_CODE_ONLY( \
                YA_ECS_ERROR_CODE_ECS_UNINITIALIZED); \
            goto to_exit; \
        } \
        \
        bool \
            failed = false; \
        ya_ecs_component_index_t \
            found = 0; \
        \
        for( \
            ya_ecs_entity_t \
                __VAR_entity = 0; \
            __VAR_entity < ya_ecs_entity_array_filled; \
            __VAR_entity++ \
        ) { \
            if( \
                (__EXPR_lambda__CAN_USE__entity) == true && \
                ya_ecs_entity_array[__VAR_entity].flags.destroyed == false\
            ) { \
                if( \
                    ya_ll_entities_found_spawn_and_append_after_node( \
                        __io_entities_found_head, \
                        __VAR_entity \
                    ) == nullptr \
                ) { \
                    failed = true; \
                    result = YA_ERR_CODE_ONLY( \
                        YA_ECS_ERROR_CODE_ECS_UNINITIALIZED); \
                    break; \
                } else { \
                    found++; \
                }\
            } \
        }\
        if(!failed) { \
            result = YA_OK; \
        } \
        if(!found) { \
            result = YA_ERR_CODE_ONLY(YA_QUERY_ERROR_CODE_QUERY_YIELDED_NO_MATCHES); \
        } \
        to_exit: \
        result; \
    })

[[nodiscard]]
ya_result_t
ya_query_state(
    YA_IN struct ya_ecs_state_st i_state,
    YA_OUT ya_ecs_state_index_t *o_state_index
);

[[nodiscard]]
ya_result_t
ya_query_state_load_i64(
    YA_IN struct ya_ecs_state_st i_state,
    YA_OUT ya_ecs_state_value_i64_t *o_i64
);

[[nodiscard]]
ya_result_t
ya_query_state_save_i64(
    YA_IN struct ya_ecs_state_st i_state,
    YA_IN ya_ecs_state_value_i64_t i_i64
);

[[nodiscard]]
ya_result_t
ya_query_state_load_f64(
    YA_IN struct ya_ecs_state_st i_state,
    YA_OUT ya_ecs_state_value_f64_t *o_f64
);


[[nodiscard]]
ya_result_t
ya_query_state_save_f64(
    YA_IN struct ya_ecs_state_st i_state,
    YA_IN ya_ecs_state_value_f64_t i_f64
);
