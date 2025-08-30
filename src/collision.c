#include "../module/engine/ecs/ya_ecs.h"
#include "../module/engine/ecs/ya_query.h"
#include "../module/engine/ya_init.h"
#include "../module/engine/components/ya_collision_box.h"
#include "../module/engine/systems/ya_system_collision_detection.h"
#include "../module/engine/components/ya_coord.h"
#include "../module/engine/components/ya_rect.h"
#include "../module/engine/components/ya_scale.h"
#include "../module/engine/ya_engine_levels.h"
#include "../module/common/ya_errors.h"
#include "../module/common/ya_log.h"
#include <SDL3/SDL_rect.h>

YA_LL_DEFINE_BODY(collided_entities, ya_ecs_entity_t);
YA_ECS_ENGINE_COMPONENT_REGISTRATION_CREATE_VARIABLE(collision_box);

ya_result_t
ya_ecs_engine_component_collision_box_data_sweeper(
    YA_IN ya_ecs_component_data_t *i_component_data
) {
    struct ya_ecs_engine_component_collision_box_data_st *data =
        (struct ya_ecs_engine_component_collision_box_data_st*)i_component_data;

    if(data->collided_entites)
        ya_ll_collided_entities_destroy_list(&(data->collided_entites));

    return YA_OK;
}

void
ya_ecs_engine_component_collision_box_finalize()
{
    YA_ECS_ENGINE_COMPONENT_REGISTRATION_FINALIZE(
        collision_box,
        struct ya_ecs_engine_component_collision_box_data_st,
        ya_ecs_engine_component_collision_box_data_sweeper
    );
}

YA_ECS_ENGINE_SYSTEM_CREATE_VARIABLE(collision_detection);

bool
ya_ecs_engine_system_collision_detection_check(
    YA_IN struct ya_ecs_engine_component_collision_box_data_st *i_collision_box_data_1,
    YA_IN struct ya_type_coord_st *i_coord_data_1,
    YA_IN struct ya_ecs_engine_component_collision_box_data_st *i_collision_box_data_2,
    YA_IN struct ya_type_coord_st *i_coord_data_2
) {
    float
        box1_left   = i_coord_data_1->x,
        box1_right  = i_coord_data_1->x + i_collision_box_data_1->rect.width,
        box1_top    = i_coord_data_1->y,
        box1_bottom = i_coord_data_1->y + i_collision_box_data_1->rect.height;

    float
        box2_left   = i_coord_data_2->x,
        box2_right  = i_coord_data_2->x + i_collision_box_data_2->rect.width,
        box2_top    = i_coord_data_2->y,
        box2_bottom = i_coord_data_2->y + i_collision_box_data_2->rect.height;

    if (box1_bottom <=    box2_top) return false; // A is above B
    if (box1_top    >= box2_bottom) return false; // A is below B
    if (box1_right  <=   box2_left) return false; // A is to the left of B
    if (box1_left   >=  box2_right) return false; // A is to the right of B

    return true;
}

[[nodiscard]]
ya_result_t
ya_ecs_engine_system_collision_detection_fetch_needed_component_data(
    YA_IN ya_ecs_entity_t i_entity, // We know these components exist in this entity.
    YA_OUT struct ya_ecs_engine_component_collision_box_data_st **o_collison_box_data,
    YA_OUT struct ya_type_coord_st **o_coord_data
) {

    YA_DEBUG_ASSERT(
        ya_is_initialized()
    ) {return YA_ERR_CODE_ONLY(YA_INIT_ERROR_CODE_YABGE_UNINITIALZIED);}

    YA_DEBUG_ASSERT(
        o_collison_box_data != nullptr &&
        o_coord_data        != nullptr
    ) {return YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA);}

    ya_ecs_component_per_entity_index_t
        collision_box_component_per_entity_index = 0,
        coord_component_per_entity_index         = 0;

    YA_RESULT_ON_ERR_EXT(
        ya_query_component_in_entity(
            i_entity,
            ya_ecs_engine_component_collision_box_registration,
            &collision_box_component_per_entity_index
        ),
        result
    ) {
        return YA_RESULT_APPEND_TRACE(result);
    }

    YA_RESULT_ON_ERR_EXT(
        ya_query_component_in_entity(
            i_entity,
            ya_ecs_engine_component_coord_registration,
            &coord_component_per_entity_index
        ),
        result
    ) {
        return YA_RESULT_APPEND_TRACE(result);
    }

    struct ya_ecs_engine_component_collision_box_data_st
        *collision_box_data = YA_ECS_COMPONENT_DATA_POINTER_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(
            i_entity, collision_box_component_per_entity_index, struct ya_ecs_engine_component_collision_box_data_st);

    struct ya_type_coord_st
        *coord_data = YA_ECS_COMPONENT_DATA_POINTER_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(
            i_entity, coord_component_per_entity_index, struct ya_type_coord_st );

    if(collision_box_data->flags.inherit_rect_from_component)
    {
        ya_ecs_component_per_entity_index_t
            rect_component_per_entity_index  = 0,
            scale_component_per_entity_index = 0;

        YA_RESULT_ON_ERR_EXT(
            ya_query_component_in_entity(
                i_entity,
                ya_ecs_engine_component_rect_registration,
                &rect_component_per_entity_index
            ),
            result
        ) {
            return YA_RESULT_APPEND_TRACE(result);
        }

        struct ya_type_rect_st
            *rect_data = YA_ECS_COMPONENT_DATA_POINTER_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(
                i_entity, rect_component_per_entity_index, struct ya_type_rect_st);

        if(
            YA_RESULT_IS_OK(
                ya_query_component_in_entity(
                    i_entity,
                    ya_ecs_engine_component_scale_registration,
                    &scale_component_per_entity_index
                )
            )
        ) {
            ya_type_scale_t
                *scale_data = YA_ECS_COMPONENT_DATA_POINTER_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(
                    i_entity, scale_component_per_entity_index, ya_type_scale_t);
            collision_box_data->rect.width  = rect_data->width * (float)(*scale_data);
            collision_box_data->rect.height = rect_data->height * (float)(*scale_data);
        }
        else
        {
            collision_box_data->rect.width  = rect_data->width;
            collision_box_data->rect.height = rect_data->height;
        }
    }

    *o_collison_box_data = collision_box_data;
    *o_coord_data = coord_data;

    return YA_OK;
}

ya_result_t
ya_ecs_engine_system_collision_detection_function()
{
    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    YA_LOG(
        YA_ECS_ENGINE_SYSTEM_COLLISION_DETECTION_LOG_NAMESPACE_TRACE,
        "Starting collision detection system."
    );

    struct ya_ll_entities_found_st
        *query_list
            = ya_ll_entities_found_spawn_node(YA_ECS_COMMON_UNSET_VALUE);

    YA_DEBUG_ASSERT(ya_is_initialized())
    {
        returns = YA_ERR_CODE_ONLY(YA_INIT_ERROR_CODE_YABGE_UNINITIALZIED);
        goto on_err;
    }

    if(query_list == nullptr)
    {
        returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_ALLOCATION_FAILED);
        goto on_err;
    }

    YA_RESULT_ON_ERR_EXT(
        YA_QUERY_ENTITY(
            entity,
            (
                ya_query_component_in_entity_exists(entity, ya_ecs_engine_component_collision_box_registration)
                &&
                ya_query_component_in_entity_exists(entity, ya_ecs_engine_component_coord_registration)
            ),
            query_list
        ),
        result
    ) {
        if(
            YA_RESULT_HAS_CODE(result) &&
            YA_RESULT_IS_CODE_EQUAL(result, YA_QUERY_ERROR_CODE_QUERY_YIELDED_NO_MATCHES)
        ) {
            goto on_success;
        }
    }

    YA_DEBUG_BLOCK
    {
        size_t i = 0;
        YA_LL_FOREACH(YA_LL_NEXT(query_list), _) {i++;}
        YA_LOG(
            YA_ECS_ENGINE_SYSTEM_COLLISION_DETECTION_LOG_NAMESPACE_TRACE,
                "Found %lu entities that contained a collision box & coord component.",
                    i);
    }

    /// Clean collision lists
    YA_LL_FOREACH(YA_LL_NEXT(query_list), entity_node)
    {
        struct ya_ecs_engine_component_collision_box_data_st
            *collision_box = nullptr;

        struct ya_type_coord_st
            *coord = nullptr;

        YA_RESULT_ON_ERR_EXT(
            ya_ecs_engine_system_collision_detection_fetch_needed_component_data(
                YA_LL_DATA(entity_node),
                &collision_box,
                &coord
            ),
            result
        ) {
            returns = YA_RESULT_APPEND_TRACE(result);
            goto on_err;
        }

        if(
            collision_box->collided_entites != nullptr &&
            YA_LL_NEXT(collision_box->collided_entites) != nullptr
        ) {
            ya_ll_collided_entities_destroy_list(&(YA_LL_NEXT(collision_box->collided_entites)));
        }
    }

    /// Check collisions
    YA_LL_FOREACH(YA_LL_NEXT(query_list), entity_node)
    {

        struct ya_ecs_engine_component_collision_box_data_st
            *collision_box = nullptr;

        struct ya_type_coord_st
            *coord = nullptr;

        YA_RESULT_ON_ERR_EXT(
            ya_ecs_engine_system_collision_detection_fetch_needed_component_data(
                YA_LL_DATA(entity_node),
                &collision_box,
                &coord
            ),
            result
        ) {
            returns = YA_RESULT_APPEND_TRACE(result);
            goto on_err;
        }

        // YA_DEBUG_BLOCK
        // {
        //     SDL_SetRenderDrawColor(ya_init_yabge_context()->sdl3.renderer,
        //         123, 99, 56, 122);
        //     SDL_RenderFillRect(ya_init_yabge_context()->sdl3.renderer, &(SDL_FRect){
        //         .x = coord->x,
        //         .y = coord->y,
        //         .w = collision_box->rect.width,
        //         .h = collision_box->rect.height
        //     });
        // }

        YA_LL_FOREACH(YA_LL_NEXT(entity_node), comparison_entity_node)
        {

            struct ya_ecs_engine_component_collision_box_data_st
                *comparison_collision_box = nullptr;

            struct ya_type_coord_st
                *comparison_coord = nullptr;

            YA_RESULT_ON_ERR_EXT(
                ya_ecs_engine_system_collision_detection_fetch_needed_component_data(
                    YA_LL_DATA(comparison_entity_node),
                    &comparison_collision_box,
                    &comparison_coord
                ),
                result
            ) {
                returns = YA_RESULT_APPEND_TRACE(result);
                goto on_err;
            }

            if(
                ya_ecs_engine_system_collision_detection_check(
                    collision_box,
                    coord,
                    comparison_collision_box,
                    comparison_coord
                ) == true
            ) {
                YA_LOG(
                    YA_ECS_ENGINE_SYSTEM_COLLISION_DETECTION_LOG_NAMESPACE_TRACE,
                    "Collision detected between entities %ld & %ld",
                    (int64_t)YA_LL_DATA(entity_node), (int64_t)YA_LL_DATA(comparison_entity_node)
                );

                if(
                    ya_ll_collided_entities_spawn_and_append_after_node(
                        collision_box->collided_entites,
                        YA_LL_DATA(comparison_entity_node)
                    ) == nullptr
                ) {
                    returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_ALLOCATION_FAILED);
                    goto on_err;
                }

                if(
                    ya_ll_collided_entities_spawn_and_append_after_node(
                        comparison_collision_box->collided_entites,
                        YA_LL_DATA(entity_node)
                    ) == nullptr
                ) {
                    returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_ALLOCATION_FAILED);
                    goto on_err;
                }
            }
        }
    }

on_success:

    if(query_list)
        ya_ll_entities_found_destroy_list(&query_list);

    YA_LOG(
        YA_ECS_ENGINE_SYSTEM_COLLISION_DETECTION_LOG_NAMESPACE_TRACE,
        "Collision detection system exited successfully."
    );

    return YA_OK;

on_err:

    if(query_list)
        ya_ll_entities_found_destroy_list(&query_list);

    YA_LOG(
        YA_ECS_ENGINE_SYSTEM_COLLISION_DETECTION_LOG_NAMESPACE_ERROR,
        "Collision detection system failed."
    );

    return returns;

}

ya_result_t
ya_ecs_engine_system_collision_detection_finalize_and_add()
{
    __auto_type result = YA_ECS_ENGINE_SYSTEM_FINALIZE_AND_ADD(
        collision_detection,
        ya_ecs_engine_system_collision_detection_function,
        YA_ECS_ENGINE_SYSTEM_LEVEL_COLLISION_DETECTION
    );
    return YA_RESULT_APPEND_TRACE(result);
}
