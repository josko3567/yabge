#include "../module/engine/ecs/ya_query.h"
#include "../module/xmva/ya_ecgen_body.h"
#include "../module/common/ya_debug.h"

YA_ECGEN_BODY(
    query, QUERY,
    QUERY_YIELDED_NO_MATCHES,
        "A query of any kind has yielded no matches for the query parameters."
)

YA_LL_DEFINE_BODY(
    entities_found, ya_ecs_entity_t);

bool
ya_ecs_entity_contains_component(
    YA_IN ya_ecs_entity_t i_entity,
    YA_IN struct ya_ecs_component_registration_st
        i_component_registration
) {
    struct ya_ecs_entity_entry_st entity_entry
        = ya_ecs_entity_array[i_entity];
    for(ya_ecs_component_per_entity_index_t i = 0; i < entity_entry.component_count; i++)
    {
        ya_ecs_component_index_t j = entity_entry.component_index[i];
        if(ya_ecs_component_array[j].type_uid
            == i_component_registration.type_uid)
            return true;
    }
    return false;
}

[[nodiscard]]
ya_result_t
ya_query_state(
    YA_IN ya_ecs_object_type_uid_t i_state_type_uid,
    YA_OUT ya_ecs_state_index_t *o_state_index
) {
    YA_DEBUG_ASSERT(ya_ecs_is_initialized()) {
        return YA_ERR_CODE_ONLY(YA_ECS_ERROR_CODE_ECS_UNINITIALIZED);
    }
    for(ya_ecs_state_index_t i = 0; i < YA_ECS_MAX_COMPONENTS_PER_ENTITY_ALLOWED; i++)
    {

    }

}

[[nodiscard]]
ya_result_t
ya_query_state_load_i64(
    YA_IN ya_ecs_object_type_uid_t i_state_type_uid,
    YA_OUT ya_ecs_state_value_i64_t *o_i64
);

[[nodiscard]]
ya_result_t
ya_query_state_save_i64(
    YA_IN ya_ecs_object_type_uid_t i_state_type_uid,
    YA_IN ya_ecs_state_value_i64_t i_i64
);


[[nodiscard]]
ya_result_t
ya_query_state_load_f64(
    YA_IN ya_ecs_object_type_uid_t i_state_type_uid,
    YA_OUT ya_ecs_state_value_f64_t *o_f64
);

[[nodiscard]]
ya_result_t
ya_query_state_save_f64(
    YA_IN ya_ecs_object_type_uid_t i_state_type_uid,
    YA_IN ya_ecs_state_value_f64_t i_f64
);
