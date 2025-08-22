#include "../module/engine/ecs/ya_ecs.h"
#include "../module/engine/components/ya_engine_levels.h"
#include "../module/common/ya_result.h"
#include "../module/common/ya_debug.h"
#include "../module/common/ya_ll.h"
#include <stdatomic.h>

#define YA_ECS_SYSTEM_DELAYED_ENTITY_DESTROYER_NAME "etdst"
#define YA_ECS_SYSTEM_DELAYED_COMPONENT_DESTROYER_NAME "cmdst"
YA_ECS_ENGINE_SYSTEM_CREATE_VARIABLE(delayed_entity_destroyer);
YA_ECS_ENGINE_SYSTEM_CREATE_VARIABLE(delayed_component_destroyer);

ya_result_t
ya_ecs_system_delayed_entity_destroyer_function()
{
    YA_DEBUG_ASSERT(ya_ecs_is_initialized())
    {
        return YA_ERR_CODE_ONLY(YA_ECS_ERROR_CODE_ECS_UNINITIALIZED);
    }

    YA_LL_FOREACH(
        YA_LL_NEXT(ya_ecs_entity_destroy_queue),
        entity_node
    ) {
        printf("%d\n", atomic_load(&ya_ecs_entity_array_filled));
        YA_RESULT_ON_ERR_EXT(
            ya_ecs_entity_destroy_action(YA_LL_DATA(entity_node)),
            result
        ) {
            return YA_RESULT_APPEND_TRACE(result);
        }
        ya_ll_entity_destroy_queue_destroy_node(
            entity_node,
            ya_ecs_entity_destroy_queue
        );
    }
    YA_LL_NEXT(ya_ecs_entity_destroy_queue) = nullptr;
    return YA_OK;
}

ya_result_t
ya_ecs_system_delayed_entity_destroyer_add()
{
    YA_ECS_ENGINE_SYSTEM_FINALIZE(
        delayed_entity_destroyer,
        ya_ecs_system_delayed_entity_destroyer_function
    );

    __auto_type result = ya_ecs_system_add_to_relative_level(
        ya_ecs_engine_system_delayed_entity_destroyer,
        YA_ECS_ENGINE_SYSTEM_LEVEL_DESTROYER_ENTITY
    );

    return YA_RESULT_APPEND_TRACE(result);
}

ya_result_t
ya_ecs_system_delayed_component_destroyer_function()
{
    YA_DEBUG_ASSERT(ya_ecs_is_initialized())
    {
        return YA_ERR_CODE_ONLY(YA_ECS_ERROR_CODE_ECS_UNINITIALIZED);
    }

    YA_LL_FOREACH(
        YA_LL_NEXT(ya_ecs_component_destroy_queue),
        component_node
    ) {
        YA_RESULT_ON_ERR_EXT(
            ya_ecs_component_destroy_action(YA_LL_DATA(component_node)),
            result
        ) {
            return YA_RESULT_APPEND_TRACE(result);
        }
        ya_ll_component_destroy_queue_destroy_node(
            component_node,
            ya_ecs_component_destroy_queue
        );
    }
    YA_LL_NEXT(ya_ecs_component_destroy_queue) = nullptr;
    return YA_OK;
}

ya_result_t
ya_ecs_system_delayed_component_destroyer_add()
{
    YA_ECS_ENGINE_SYSTEM_FINALIZE(
        delayed_component_destroyer,
        ya_ecs_system_delayed_component_destroyer_function
    );

    __auto_type result = ya_ecs_system_add_to_relative_level(
        ya_ecs_engine_system_delayed_component_destroyer,
        YA_ECS_ENGINE_SYSTEM_LEVEL_DESTROYER_COMPONENTS
    );

    return YA_RESULT_APPEND_TRACE(result);
}
