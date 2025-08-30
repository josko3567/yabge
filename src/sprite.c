#include "../module/common/ya_log.h"
#include "../module/common/ya_nowarn.h"
#include "../module/engine/ecs/ya_ecs.h"
#include "../module/engine/ecs/ya_query.h"
#include "../module/engine/ya_init.h"
#include "../module/engine/ya_engine_levels.h"
#include "../module/engine/ya_types.h"

#include "../module/engine/components/ya_sprite.h"
#include "../module/engine/components/ya_coord.h"
#include "../module/engine/components/ya_scale.h"
#include "../module/engine/components/ya_rect.h"

#include "../module/engine/systems/ya_system_sprite_renderer.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_surface.h>
#include <SDL3_image/SDL_image.h>

YA_ECS_ENGINE_COMPONENT_REGISTRATION_CREATE_VARIABLE(sprite);
YA_ECS_ENGINE_SYSTEM_CREATE_VARIABLE(sprite_renderer);

[[nodiscard]]
ya_result_t
ya_ecs_engine_component_sprite_sweeper(
    YA_IN ya_ecs_component_data_t *i_component_data
) {
    struct ya_ecs_engine_component_sprite_data_st *data =
        (struct ya_ecs_engine_component_sprite_data_st*)i_component_data;

    if(data->filepath != nullptr)
        free(data->filepath);

    if(data->texture)
        SDL_DestroyTexture(data->texture);

    return YA_OK;
}

[[nodiscard]]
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
            ya_query_component_in_entity_exists(entity, ya_ecs_engine_component_sprite_registration),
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
            YA_ECS_ENGINE_SYSTEM_SPRITE_RENDERER_LOG_NAMESPACE_TRACE,
                "Found %lu entities that contained a sprite component.",
                    i);
    }

    YA_LL_FOREACH(YA_LL_NEXT(query_list), entity_node)
    {
        ya_ecs_component_per_entity_index_t sprite_component_per_entity_index = 0;
        ya_ecs_entity_t current_entity_index = YA_LL_DATA(entity_node);

        YA_RESULT_ON_ERR_EXT(
            ya_query_component_in_entity(
                current_entity_index,
                ya_ecs_engine_component_sprite_registration,
                &sprite_component_per_entity_index
            ),
            result
        ) {
            returns = YA_RESULT_APPEND_TRACE(result);
            goto on_err;
        }

        ya_ecs_component_index_t component_index
            = YA_ECS_COMPONENT_INDEX_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(
                current_entity_index, sprite_component_per_entity_index
            );

        struct ya_ecs_component_entry_st sprite_component
            = YA_ECS_COMPONENT_ENTRY_FROM_COMPONENT_INDEX(component_index);

        struct ya_ecs_engine_component_sprite_data_st *sprite_data
            = YA_ECS_COMPONENT_DATA_POINTER_FROM_COMPONENT_INDEX(
                component_index, struct ya_ecs_engine_component_sprite_data_st
            );

        YA_DEBUG_ASSERT(
            sprite_data->filepath != nullptr
        ) {
            returns = YA_ERR_CODE(
                YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA,
                "Invalid sprite filepath",
                "Sprite filepath was a nullptr!"
            );
            goto on_err;
        }

        struct ya_yabge_context_st *context = ya_init_yabge_context();

        if(sprite_data->texture == nullptr)
        {
            YA_LOG
            (
                YA_ECS_ENGINE_SYSTEM_SPRITE_RENDERER_LOG_NAMESPACE_TRACE,
                "Sprite did not have it's texture initialized. Initializing with IMG_LoadTexture."
            );

            SDL_Texture *texture = IMG_LoadTexture(context->sdl3.renderer, sprite_data->filepath);

            if(texture == nullptr)
            {
                returns = YA_ERR_CODE_FORMAT(
                    YA_COMMON_ERROR_CODE_SDL3_FAILURE,
                    "IMG_LoadTexture failed...",
                    "SDL_GetError: '%s'",
                    SDL_GetError()
                );
                goto on_err;
            }

            if(
                SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST) == false
            ) {
                returns = YA_ERR_CODE_FORMAT(
                    YA_COMMON_ERROR_CODE_SDL3_FAILURE,
                    "SDL_SetTextureScaleMode failed...",
                    "SDL_GetError: '%s'",
                    SDL_GetError()
                );
                goto on_err;
            }

            sprite_data->texture = texture;

        }

        ya_type_coord_t coord = YA_TYPE_COORD_DEFAULT_VALUE;
        ya_type_scale_t scale = YA_TYPE_SCALE_DEFAULT_VALUE;
        ya_type_rect_t  rect  =  YA_TYPE_RECT_DEFAULT_VALUE;

        ya_ecs_component_per_entity_index_t
            coord_component_per_entity_index = YA_ECS_COMPONENT_INDEX_UNSET_VALUE,
            scale_component_per_entity_index = YA_ECS_COMPONENT_INDEX_UNSET_VALUE,
            rect_component_per_entity_index  = YA_ECS_COMPONENT_INDEX_UNSET_VALUE;

        YA_RESULT_ON_ERR_EXT(
            ya_query_component_in_entity(
                current_entity_index,
                ya_ecs_engine_component_coord_registration,
                &coord_component_per_entity_index
            ),
            result
        ) {
            if(
                !(
                    YA_RESULT_HAS_CODE(result) &&
                    YA_RESULT_IS_CODE_EQUAL(result, YA_QUERY_ERROR_CODE_QUERY_YIELDED_NO_MATCHES)
                )
            ) {
                returns = YA_RESULT_APPEND_TRACE(result);
                goto on_err;
            }
        }

        YA_RESULT_ON_ERR_EXT(
            ya_query_component_in_entity(
                current_entity_index,
                ya_ecs_engine_component_scale_registration,
                &scale_component_per_entity_index
            ),
            result
        ) {
            if(
                !(
                    YA_RESULT_HAS_CODE(result) &&
                    YA_RESULT_IS_CODE_EQUAL(result, YA_QUERY_ERROR_CODE_QUERY_YIELDED_NO_MATCHES)
                )
            ) {
                returns = YA_RESULT_APPEND_TRACE(result);
                goto on_err;
            }
        }

        if(sprite_data->flags.use_rect_component_for_texture_rect == true)
        {
            YA_RESULT_ON_ERR_EXT(
                ya_query_component_in_entity(
                    current_entity_index,
                    ya_ecs_engine_component_rect_registration,
                    &rect_component_per_entity_index
                ),
                result
            ) {
                returns = YA_RESULT_APPEND_TRACE(result);
                goto on_err;
            }
        }
        else
        {
            YA_LOG(
                YA_ECS_ENGINE_SYSTEM_SPRITE_RENDERER_LOG_NAMESPACE_TRACE,
                "Getting rect from texture."
            );

            if(!SDL_GetTextureSize(
                sprite_data->texture, &rect.width, &rect.height)
            ) {
                returns = YA_ERR_CODE_FORMAT(
                    YA_COMMON_ERROR_CODE_SDL3_FAILURE,
                    "SDL_GetTextureSize failed...", "SDL_GetError: '%s'",
                    SDL_GetError()
                );
                goto on_err;
            }
        }

        if(coord_component_per_entity_index > YA_ECS_COMPONENT_INDEX_UNSET_VALUE)
        {
            ya_type_coord_t component_coord_data =
                YA_ECS_COMPONENT_DATA_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(
                    current_entity_index, coord_component_per_entity_index, ya_type_coord_t);

            coord = component_coord_data;
        }

        if(scale_component_per_entity_index > YA_ECS_COMPONENT_INDEX_UNSET_VALUE)
        {
            ya_type_scale_t component_scale_data =
                YA_ECS_COMPONENT_DATA_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(
                    current_entity_index, scale_component_per_entity_index, ya_type_scale_t);

            scale = component_scale_data;
        }

        if(rect_component_per_entity_index > YA_ECS_COMPONENT_INDEX_UNSET_VALUE)
        {
            ya_type_rect_t component_rect_data =
                YA_ECS_COMPONENT_DATA_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(
                    current_entity_index, rect_component_per_entity_index, ya_type_rect_t);

            rect = component_rect_data;
        }

        if(sprite_data->flags.update_rect_component_with_texture_rect == true)
        {

            YA_LOG(
                YA_ECS_ENGINE_SYSTEM_SPRITE_RENDERER_LOG_NAMESPACE_TRACE,
                "Transfering texture rect to the entities rect component."
            );

            ya_ecs_component_per_entity_index_t
                private_rect_component_per_entity_index = YA_ECS_COMPONENT_INDEX_UNSET_VALUE;

            YA_RESULT_ON_ERR_EXT(
                ya_query_component_in_entity(
                    current_entity_index,
                    ya_ecs_engine_component_rect_registration,
                    &private_rect_component_per_entity_index
                ),
                result
            ) {
                returns = YA_RESULT_APPEND_TRACE(result);
                goto on_err;
            }

            ya_type_rect_t *component_rect_data =
                YA_ECS_COMPONENT_DATA_POINTER_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(
                    current_entity_index, private_rect_component_per_entity_index, ya_type_rect_t);

            component_rect_data->height = rect.height;
            component_rect_data->width  = rect.width;
        }

        SDL_FRect sdl_rect = {
            .x = coord.x,
            .y = coord.y,
            .w = rect.width  * scale,
            .h = rect.height * scale
        };

        SDL_RenderTexture(context->sdl3.renderer, sprite_data->texture, NULL, &sdl_rect);

    }

on_success:

    if(query_list)
        ya_ll_entities_found_destroy_list(&query_list);

    return YA_OK;

on_err:

    if(query_list)
        ya_ll_entities_found_destroy_list(&query_list);

    return returns;

}

void
ya_ecs_engine_component_sprite_finalize()
{
    YA_ECS_ENGINE_COMPONENT_REGISTRATION_FINALIZE(
        sprite,
        struct ya_ecs_engine_component_sprite_data_st,
        ya_ecs_engine_component_sprite_sweeper
    );
}

[[nodiscard]]
ya_result_t
ya_ecs_engine_system_sprite_renderer_finalize_and_add()
{
    ya_result_t returns = YA_ECS_ENGINE_SYSTEM_FINALIZE_AND_ADD(
        sprite_renderer,
        ya_ecs_engine_system_sprite_renderer_function,
        YA_ECS_ENGINE_SYSTEM_LEVEL_SPRITE_RENDERER
    );
    return YA_RESULT_APPEND_TRACE(returns);
}
