#include "../module/common/ya_log.h"
#include "../module/engine/ecs/ya_ecs.h"
#include "../module/engine/ecs/ya_query.h"
#include "../module/engine/components/ya_sprite.h"
#include "../module/engine/components/ya_coord.h"
#include "../module/engine/ya_engine_levels.h"

YA_ECS_ENGINE_COMPONENT_REGISTRATION_CREATE_VARIABLE(sprite);
YA_ECS_ENGINE_SYSTEM_CREATE_VARIABLE(sprite_renderer);

void
ya_ecs_engine_component_sprite_finalize()
{
    YA_ECS_ENGINE_COMPONENT_REGISTRATION_FINALIZE(
        sprite,
        struct ya_ecs_engine_component_sprite_data_st
    );
}


ya_result_t
ya_ecs_engine_system_sprite_renderer_function()
{
    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    YA_LOG(
        YA_ECS_ENGINE_SYSTEM_SPRITE_RENDERER_LOG_NAMESPACE_TRACE,
        "Starting sprite renderer."
    );

    struct ya_ll_entities_found_st
        *query_list
            = ya_ll_entities_found_spawn_node(YA_ECS_COMMON_UNSET_VALUE);

    if(query_list == nullptr)
    {
        returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_ALLOCATION_FAILED);
        goto on_err;
    }

    YA_RESULT_ON_ERR_EXT(
        YA_QUERY_ENTITY(
            entity,
                ya_ecs_entity_contains_component(entity, ya_ecs_engine_component_sprite_registration)
                &&
                ya_ecs_entity_contains_component(entity, ya_ecs_engine_component_coord_registration),
            query_list
        ),
        result
    ) {

    }

    if(query_list)
        ya_ll_entities_found_destroy_list(&query_list);

    return YA_OK;

on_err:

    if(query_list)
        ya_ll_entities_found_destroy_list(&query_list);

    return returns;

}

ya_result_t
ya_ecs_engine_system_sprite_renderer_add()
{
    ya_result_t returns = YA_ECS_ENGINE_SYSTEM_FINALIZE_AND_ADD(
        sprite_renderer,
        ya_ecs_engine_system_sprite_renderer_function,
        YA_ECS_ENGINE_SYSTEM_LEVEL_SPRITE_RENDERER
    );
    return YA_RESULT_APPEND_TRACE(returns);
}
