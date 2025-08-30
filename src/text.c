#include "../module/engine/ecs/ya_ecs.h"
#include "../module/engine/ecs/ya_query.h"
#include "../module/engine/components/ya_text.h"
#include "../module/engine/components/ya_coord.h"
#include "../module/engine/systems/ya_system_text_renderer.h"
#include "../module/engine/ya_engine_levels.h"
#include "../module/common/ya_log.h"
#include "../module/engine/ya_init.h"
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_surface.h>
#include <SDL3_ttf/SDL_ttf.h>

YA_ECS_ENGINE_COMPONENT_REGISTRATION_CREATE_VARIABLE(text);

[[nodiscard]]
ya_result_t
ya_ecs_engine_component_text_sweeper(
    YA_IN ya_ecs_component_data_t *i_component_data
) {
    struct ya_ecs_engine_component_text_data_st *data =
        (struct ya_ecs_engine_component_text_data_st*)i_component_data;

    if(data->format != nullptr)
        free(data->format);

    if(data->font.file != nullptr)
        free(data->font.file);

    if(data->__text_surface)
        SDL_DestroySurface(data->__text_surface);

    if(data->__text_texture)
        SDL_DestroyTexture(data->__text_texture);

    return YA_OK;
}

void
ya_ecs_engine_component_text_finalize()
{
    YA_ECS_ENGINE_COMPONENT_REGISTRATION_FINALIZE(
        text,
        struct ya_ecs_engine_component_text_data_st,
        ya_ecs_engine_component_text_sweeper
    );
}

/*** SYSTEMS */
YA_ECS_ENGINE_SYSTEM_CREATE_VARIABLE(text_renderer);

#define YA_TEXT_PRINTF_FORMAT_SIGIL '%'
#define YA_TEXT_PRINTF_FORMAT_STATE 'S'

enum ya_text_printf_state_en
{
    YA_TEXT_PRINTF_STATE_MOVING,
    YA_TEXT_PRINTF_STATE_SIGIL_ENCOUNTERED
};

[[nodiscard]]
ya_result_t
ya_text_printf(
    YA_IN  struct ya_ecs_engine_component_text_data_st *i_data,
    YA_OUT sds *o_sds_string
) {
    enum ya_text_printf_state_en
        state = YA_TEXT_PRINTF_STATE_MOVING;
    sds
        output = sdsnew("");
    size_t
        arg_i = 0;
    ya_result_t
        returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    if(output == nullptr)
    {
        returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_ALLOCATION_FAILED);
        goto on_err;
    }

    for(size_t i = 0; i_data->format[i] != '\0'; i++)
    {
        char ch = i_data->format[i];
        switch(state)
        {
            case YA_TEXT_PRINTF_STATE_MOVING:
            {
                switch(ch) {
                    case YA_TEXT_PRINTF_FORMAT_SIGIL:
                    {
                        state = YA_TEXT_PRINTF_STATE_SIGIL_ENCOUNTERED;
                    }
                    break;

                    default:
                    {
                        output = sdscatlen(output, &ch, sizeof(char));
                        if(output == nullptr)
                        {
                            returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_ALLOCATION_FAILED);
                            goto on_err;
                        }
                    }
                    break;
                }
            }
            break;

            case YA_TEXT_PRINTF_STATE_SIGIL_ENCOUNTERED:
            {
                switch(ch)
                {
                    case YA_TEXT_PRINTF_FORMAT_SIGIL:
                    {
                        output = sdscatlen(output, "%", sizeof(char));
                        if(output == nullptr)
                        {
                            returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_ALLOCATION_FAILED);
                            goto on_err;
                        }
                    }
                    break;

                    case YA_TEXT_PRINTF_FORMAT_STATE:
                    {
                        if(arg_i >= YA_ECS_ENGINE_COMPONENT_TEXT_DATA_MAX_ARGS)
                        {
                            returns = YA_ERR_CODE_FORMAT(
                                YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA,
                                "i_data->format invalid",
                                "format referees to too many arguments. Max is %ld",
                                (int64_t)YA_ECS_ENGINE_COMPONENT_TEXT_DATA_MAX_ARGS
                            );
                            goto on_err;
                        }

                        struct ya_ecs_state_st arg = i_data->args[arg_i++];

                        switch(arg.type)
                        {
                            case YA_ECS_STATE_TYPE_I64:
                            ya_ecs_state_value_i64_t i64 = 0;
                            YA_RESULT_ON_ERR_EXT(
                                ya_query_state_load_i64(
                                    arg,
                                    &i64
                                ),
                                result
                            ) {
                                returns = YA_RESULT_APPEND_TRACE(result);
                                goto on_err;
                            }
                            output = sdscatprintf(output, "%ld", i64);
                            break;

                            case YA_ECS_STATE_TYPE_F64:
                            ya_ecs_state_value_f64_t f64 = 0;
                            YA_RESULT_ON_ERR_EXT(
                                ya_query_state_load_f64(
                                    arg,
                                    &f64
                                ),
                                result
                            ) {
                                returns = YA_RESULT_APPEND_TRACE(result);
                                goto on_err;
                            }
                            output = sdscatprintf(output, "%lf", f64);
                            break;

                            default:
                            returns = YA_ERR_FORMAT(
                                "State type does not have a handler!",
                                "Please make sure to add a handler for the %ld state type.",
                                (int64_t)arg.type
                            );
                            goto on_err;
                            break;
                        }

                        if(output == nullptr)
                        {
                            returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_ALLOCATION_FAILED);
                            goto on_err;
                        }

                    }
                    break;

                    default:
                    {
                        returns = YA_ERR_CODE_FORMAT(
                            YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA,
                            "i_data->format invalid",
                            "format %%%c is not valid.",
                            ch
                        );
                        goto on_err;
                    }
                    break;
                }

                state = YA_TEXT_PRINTF_STATE_MOVING;
            }
            break;

            default:
            break;
        }
    }

    *o_sds_string = output;
    return YA_OK;

on_err:

    if(output)
        sdsfree(output);

    return returns;
}


[[nodiscard]]
ya_result_t
ya_ecs_engine_system_text_renderer_function()
{
    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    YA_LOG(
        YA_ECS_ENGINE_SYSTEM_TEXT_RENDERER_LOG_NAMESPACE_TRACE,
        "Starting text renderer."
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
            ya_query_component_in_entity_exists(entity, ya_ecs_engine_component_text_registration),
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

    YA_LL_FOREACH(YA_LL_NEXT(query_list), entity_node)
    {
        ya_ecs_component_per_entity_index_t
            text_component_per_entity_index  = 0,
            coord_component_per_entity_index = 0;
        ya_ecs_entity_t
            current_entity_index = YA_LL_DATA(entity_node);

        struct ya_type_coord_st coord = {0};

        ya_result_t result = ya_query_component_in_entity(
            current_entity_index,
            ya_ecs_engine_component_coord_registration,
            &coord_component_per_entity_index
        );

        if(
            YA_RESULT_IS_ERR(result)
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
        else
        {
            coord = YA_ECS_COMPONENT_DATA_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(
                current_entity_index, text_component_per_entity_index, struct ya_type_coord_st
            );
        }

        YA_RESULT_ON_ERR_EXT(
            ya_query_component_in_entity(
                current_entity_index,
                ya_ecs_engine_component_text_registration,
                &text_component_per_entity_index
            ),
            result
        ) {
            returns = YA_RESULT_APPEND_TRACE(result);
            goto on_err;
        }

        struct ya_ecs_engine_component_text_data_st *text_data
            = YA_ECS_COMPONENT_DATA_POINTER_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(
                current_entity_index, text_component_per_entity_index, struct ya_ecs_engine_component_text_data_st
            );

        YA_DEBUG_ASSERT(
            text_data->format    != nullptr &&
            text_data->font.file != nullptr
        ) {
            returns = YA_ERR_CODE(
                YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA,
                "text_data-> format || font invalid",
                "text_data-> format || font is/are nullptr's."
            );
            goto on_err;
        }

        sds formated_string = nullptr;
        YA_RESULT_ON_ERR_EXT(
            ya_text_printf(
                text_data,
                &formated_string
            ),
            result
        ) {
            returns = YA_RESULT_APPEND_TRACE(result);
            sdsfree(formated_string);
            goto on_err;
        }

        TTF_Font *font = TTF_OpenFont(
            text_data->font.file,
            (float)text_data->font.pt
        );

        if(font == nullptr)
        {
            returns = YA_ERR_CODE_FORMAT(
                YA_COMMON_ERROR_CODE_SDL3_FAILURE,
                "TTF_OpenFont failed...",
                "SDL_GetError: '%s'",
                SDL_GetError()
            );
            sdsfree(formated_string);
            TTF_CloseFont(font);
            goto on_err;
        }

        TTF_SetFontOutline(font, text_data->font.outline);

        if(text_data->__text_surface) {
            SDL_DestroySurface(text_data->__text_surface);
            text_data->__text_surface = nullptr;
        }

        if(text_data->__text_texture) {
            SDL_DestroyTexture(text_data->__text_texture);
            text_data->__text_texture = nullptr;
        }

        SDL_Surface *surface = TTF_RenderText_Blended_Wrapped(
            font,
            formated_string,
            sdslen(formated_string),
            text_data->font.foreground,
            0
        );

        if(surface == nullptr)
        {
            returns = YA_ERR_CODE_FORMAT(
                YA_COMMON_ERROR_CODE_SDL3_FAILURE,
                "TTF_RenderText_Blended_Wrapped failed...",
                "SDL_GetError: '%s'",
                SDL_GetError()
            );
            sdsfree(formated_string);
            TTF_CloseFont(font);
            goto on_err;
        }

        SDL_Texture *texture = SDL_CreateTextureFromSurface(ya_init_yabge_context()->sdl3.renderer, surface);

        if(texture == nullptr)
        {
            returns = YA_ERR_CODE_FORMAT(
                YA_COMMON_ERROR_CODE_SDL3_FAILURE,
                "SDL_CreateTextureFromSurface failed...",
                "SDL_GetError: '%s'",
                SDL_GetError()
            );
            SDL_DestroySurface(surface);
            sdsfree(formated_string);
            TTF_CloseFont(font);
            goto on_err;
        }

        sdsfree(formated_string);
        TTF_CloseFont(font);

        SDL_FRect rect = {
            .x = coord.x,
            .y = coord.y
        };

        if(
            SDL_GetTextureSize(
                texture,
                &rect.w,
                &rect.h
            ) == false
        ) {
            returns = YA_ERR_CODE_FORMAT(
                YA_COMMON_ERROR_CODE_SDL3_FAILURE,
                "SDL_GetTextureSize failed...",
                "SDL_GetError: '%s'",
                SDL_GetError()
            );
            SDL_DestroySurface(surface);
            SDL_DestroyTexture(texture);
            goto on_err;
        }

        if(
            SDL_RenderTexture(
                ya_init_yabge_context()->sdl3.renderer,
                texture,
                nullptr,
                &rect
            ) == false
        ) {
            returns = YA_ERR_CODE_FORMAT(
                YA_COMMON_ERROR_CODE_SDL3_FAILURE,
                "SDL_RenderTexture failed...",
                "SDL_GetError: '%s'",
                SDL_GetError()
            );
            SDL_DestroySurface(surface);
            SDL_DestroyTexture(texture);
            goto on_err;
        }

        text_data->__text_surface = surface;
        text_data->__text_texture = texture;

    }

on_success:

    YA_LOG(
        YA_ECS_ENGINE_SYSTEM_TEXT_RENDERER_LOG_NAMESPACE_TRACE,
        "Text renderer exited successfully!"
    );
    if(query_list)
        ya_ll_entities_found_destroy_list(&query_list);
    return YA_OK;

on_err:

    YA_LOG(
        YA_ECS_ENGINE_SYSTEM_TEXT_RENDERER_LOG_NAMESPACE_TRACE,
        "Text renderer failed!"
    );
    if(query_list)
        ya_ll_entities_found_destroy_list(&query_list);
    return returns;

}

[[nodiscard]]
ya_result_t
ya_ecs_engine_system_text_renderer_finalize_and_add()
{
    __auto_type result = YA_ECS_ENGINE_SYSTEM_FINALIZE_AND_ADD(
        text_renderer,
        ya_ecs_engine_system_text_renderer_function,
        YA_ECS_ENGINE_SYSTEM_LEVEL_TEXT_RENDERER
    );
    return YA_RESULT_APPEND_TRACE(result);
}
