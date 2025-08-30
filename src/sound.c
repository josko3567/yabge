#include "../module/engine/components/ya_sound.h"
#include "../module/engine/systems/ya_system_sound_player.h"
#include "../module/engine/ya_engine_levels.h"
#include "../module/engine/ya_init.h"
#include "../module/engine/ecs/ya_query.h"
#include "../module/engine/ecs/ya_ecs.h"
#include "../module/common/ya_log.h"
#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_error.h>

YA_ECS_ENGINE_COMPONENT_REGISTRATION_CREATE_VARIABLE(sound);

[[nodiscard]]
ya_result_t
ya_ecs_engine_component_sound_sweeper(
    YA_IN ya_ecs_component_data_t *i_component_data
) {
    struct ya_ecs_engine_component_sound_data_st *data =
        (struct ya_ecs_engine_component_sound_data_st*)i_component_data;

    if(data->audio_file != nullptr)
        free(data->audio_file);

    if(data->__wav_data)
        SDL_free(data->__wav_data);

    if(data->__stream)
        SDL_DestroyAudioStream(data->__stream);
    return YA_OK;
}

void
ya_ecs_engine_component_sound_finalize()
{
    YA_ECS_ENGINE_COMPONENT_REGISTRATION_FINALIZE(
        sound,
        struct ya_ecs_engine_component_sound_data_st,
        ya_ecs_engine_component_sound_sweeper
    );
}

/*** SYSTEMS */
YA_ECS_ENGINE_SYSTEM_CREATE_VARIABLE(sound_player);

[[nodiscard]]
ya_result_t
ya_ecs_engine_system_sound_player_function()
{
    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    YA_LOG(
        YA_ECS_ENGINE_SYSTEM_SOUND_PLAYER_LOG_NAMESPACE_TRACE,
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
            ya_query_component_in_entity_exists(entity, ya_ecs_engine_component_sound_registration),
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
            sound_component_per_entity_index = 0;

        ya_ecs_entity_t
            current_entity_index = YA_LL_DATA(entity_node);

        YA_RESULT_ON_ERR_EXT(
            ya_query_component_in_entity(
                current_entity_index,
                ya_ecs_engine_component_sound_registration,
                &sound_component_per_entity_index
            ),
            result
        ) {
            returns = YA_RESULT_APPEND_TRACE(result);
            goto on_err;
        }

        ya_ecs_component_index_t component_index
            = YA_ECS_COMPONENT_INDEX_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(
                current_entity_index, sound_component_per_entity_index
            );

        struct ya_ecs_engine_component_sound_data_st *sound_data
            = YA_ECS_COMPONENT_DATA_POINTER_FROM_COMPONENT_INDEX(
                component_index, struct ya_ecs_engine_component_sound_data_st
            );

        if(sound_data->__wav_data == nullptr)
        {
            if(sound_data->audio_file == nullptr)
            {
                returns = YA_ERR_CODE(
                    YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA,
                    "sound_data->audio_file invalid",
                    "sound_data->audio_file was a nullptr."
                );
                goto on_err;
            }

            // if(SDL_LoadWAV)
            SDL_AudioSpec spec;
            if(
                SDL_LoadWAV(
                    sound_data->audio_file,
                    &spec,
                    &sound_data->__wav_data,
                    &sound_data->__wav_data_len
                ) == false
            ) {
                returns = YA_ERR_CODE_FORMAT(
                    YA_COMMON_ERROR_CODE_SDL3_FAILURE,
                    "SDL_LoadWAV failed...",
                    "SDL_GetError: '%s'",
                    SDL_GetError()
                );
                goto on_err;
            }

            sound_data->__stream = SDL_CreateAudioStream(&spec, NULL);
            if (!sound_data->__stream)
            {
                returns = YA_ERR_CODE_FORMAT(
                    YA_COMMON_ERROR_CODE_SDL3_FAILURE,
                    "SDL_CreateAudioStream init...",
                    "SDL_GetError: '%s'",
                    SDL_GetError()
                );
                goto on_err;
            }
            if (!SDL_BindAudioStream(ya_init_yabge_context()->sdl3.audio_device, sound_data->__stream))
            {
                returns = YA_ERR_CODE_FORMAT(
                    YA_COMMON_ERROR_CODE_SDL3_FAILURE,
                    "SDL_BindAudioStream init...",
                    "SDL_GetError: '%s'",
                    SDL_GetError()
                );
                goto on_err;
            }

            switch(sound_data->trigger.type)
            {
                case YA_ECS_STATE_TYPE_I64:
                ya_ecs_state_value_i64_t i64 = 0;
                YA_RESULT_ON_ERR_EXT(
                    ya_query_state_load_i64(
                        sound_data->trigger,
                        &i64
                    ),
                    result
                ) {
                    returns = YA_RESULT_APPEND_TRACE(result);
                    goto on_err;
                }
                sound_data->__prev_trigger_value = (union ya_ecs_state_value_un){.i64 = i64};
                break;

                case YA_ECS_STATE_TYPE_F64:
                ya_ecs_state_value_f64_t f64 = 0;
                YA_RESULT_ON_ERR_EXT(
                    ya_query_state_load_f64(
                        sound_data->trigger,
                        &f64
                    ),
                    result
                ) {
                    returns = YA_RESULT_APPEND_TRACE(result);
                    goto on_err;
                }
                sound_data->__prev_trigger_value = (union ya_ecs_state_value_un){.f64 = f64};
                break;

                default:
                returns = YA_ERR_CODE(
                    YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA,
                    "sound_data->trigger invalid",
                    "sound_data->trigger.type was not handeled!"
                );
                goto on_err;
                break;
            }

            continue;
        }

        bool replay = false;

        switch(sound_data->trigger.type)
        {
            case YA_ECS_STATE_TYPE_I64:
            ya_ecs_state_value_i64_t i64 = 0;
            YA_RESULT_ON_ERR_EXT(
                ya_query_state_load_i64(
                    sound_data->trigger,
                    &i64
                ),
                result
            ) {
                returns = YA_RESULT_APPEND_TRACE(result);
                goto on_err;
            }
            if(sound_data->__prev_trigger_value.i64 != i64)
            {
                replay = true;
                sound_data->__prev_trigger_value = (union ya_ecs_state_value_un){.i64 = i64};
            }
            break;

            case YA_ECS_STATE_TYPE_F64:
            ya_ecs_state_value_f64_t f64 = 0;
            YA_RESULT_ON_ERR_EXT(
                ya_query_state_load_f64(
                    sound_data->trigger,
                    &f64
                ),
                result
            ) {
                returns = YA_RESULT_APPEND_TRACE(result);
                goto on_err;
            }
            if(sound_data->__prev_trigger_value.f64 != f64)
            {
                replay = true;
                sound_data->__prev_trigger_value = (union ya_ecs_state_value_un){.f64 = f64};
            }
            break;

            default:
            returns = YA_ERR_CODE(
                YA_COMMON_ERROR_CODE_INVALID_ARGUMENT_DATA,
                "sound_data->trigger invalid",
                "sound_data->trigger.type was not handeled!"
            );
            goto on_err;
            break;
        }

        if(replay != true)
            continue;

        if(SDL_ClearAudioStream(sound_data->__stream) == false)
        {
            returns = YA_ERR_CODE_FORMAT(
                YA_COMMON_ERROR_CODE_SDL3_FAILURE,
                "SDL_FlushAudioStream init...",
                "SDL_GetError: '%s'",
                SDL_GetError()
            );
            goto on_err;
        }
        if (SDL_GetAudioStreamQueued(sound_data->__stream) < ((int) sound_data->__wav_data_len)) {
            if(
                SDL_PutAudioStreamData(
                    sound_data->__stream,
                    sound_data->__wav_data,
                    (int) sound_data->__wav_data_len
                ) == false
            ) {
                returns = YA_ERR_CODE_FORMAT(
                    YA_COMMON_ERROR_CODE_SDL3_FAILURE,
                    "SDL_PutAudioStreamData init...",
                    "SDL_GetError: '%s'",
                    SDL_GetError()
                );
                goto on_err;
            }
        }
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


[[nodiscard]]
ya_result_t
ya_ecs_engine_system_sound_player_finalize_and_add()
{
    __auto_type result = YA_ECS_ENGINE_SYSTEM_FINALIZE_AND_ADD(
        sound_player,
        ya_ecs_engine_system_sound_player_function,
        YA_ECS_ENGINE_SYSTEM_LEVEL_SOUND_PLAYER
    );
    return YA_RESULT_APPEND_TRACE(result);
}
