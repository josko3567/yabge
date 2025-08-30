#include "../module/engine/states/ya_state_entities.h"
#include "../module/engine/ecs/ya_query.h"
#include "../module/engine/ecs/ya_ecs.h"

#include <stdatomic.h>

YA_ECS_ENGINE_STATE_REGISTRATION_VARIABLE(entities);
YA_ECS_ENGINE_STATE_REGISTRATION_VARIABLE(components);

[[nodiscard]]
ya_result_t
ya_ecs_engine_state_entities_registration_finalize_and_add()
{
    __auto_type result = YA_ECS_ENGINE_STATE_REGISTRATION_FINALIZE_AND_ADD(
        entities,
        YA_ECS_STATE_TYPE_I64,
        (union ya_ecs_state_value_un){.i64 = 0}
    );
    return YA_RESULT_APPEND_TRACE(result);
}

[[nodiscard]]
ya_result_t
ya_ecs_engine_state_components_registration_finalize_and_add()
{
    __auto_type result = YA_ECS_ENGINE_STATE_REGISTRATION_FINALIZE_AND_ADD(
        components,
        YA_ECS_STATE_TYPE_I64,
        (union ya_ecs_state_value_un){.i64 = 0}
    );
    return YA_RESULT_APPEND_TRACE(result);
}


ya_result_t
ya_ecs_engine_state_entities_update_value_from_global()
{
    ya_ecs_component_index_t entity_count = atomic_load(
        &ya_ecs_entity_array_filled
    );

    __auto_type result = ya_query_state_save_i64(
        ya_ecs_engine_state_entities_registration,
        (int64_t)entity_count
    );

    return YA_RESULT_APPEND_TRACE(result);
}


ya_result_t
ya_ecs_engine_state_components_update_value_from_global()
{
    ya_ecs_component_index_t component_count = atomic_load(
        &ya_ecs_component_and_component_data_array_filled
    );

    __auto_type result = ya_query_state_save_i64(
        ya_ecs_engine_state_components_registration,
        (int64_t)component_count
    );

    return YA_RESULT_APPEND_TRACE(result);
}
