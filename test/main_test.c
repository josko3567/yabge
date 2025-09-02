#include "../module/ya_main.h"
#include "../module/engine/ya_init.h"
#include "../module/common/ya_log.h"
#include "../module/engine/ecs/ya_ecs.h"
#include "../module/engine/ecs/ya_query.h"
#include "../module/engine/ya_keyboard.h"

#include "../module/engine/components/ya_coord.h"
#include "../module/engine/components/ya_rect.h"
#include "../module/engine/components/ya_scale.h"
#include "../module/engine/components/ya_sprite.h"
#include "../module/engine/components/ya_collision_box.h"
#include "../module/engine/components/ya_text.h"
#include "../module/engine/components/ya_sound.h"

#include "../module/engine/states/ya_state_deltatime.h"
#include "../module/engine/states/ya_state_entities.h"
#include "../module/engine/states/ya_state_quit.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3_image/SDL_image.h>

#define WINDOW_WIDTH 1280
#define WINDOW_HEIGHT 720
#define COMMON_SCALE  5.0

#define PIPE_VELOCITY    (-200)
#define GRAVITY_CONSTANT  (-1000.0)
#define JUMP_VELOCITY    (-500.0)
#define MAX_VELOCITY       500.0

YA_ECS_USER_COMPONENT_REGISTRATION_CREATE_VARIABLE(player);
YA_ECS_USER_COMPONENT_REGISTRATION_CREATE_VARIABLE(pipe);

YA_ECS_USER_SYSTEM_CREATE_VARIABLE(update_player);
YA_ECS_USER_SYSTEM_CREATE_VARIABLE(update_score);
YA_ECS_USER_SYSTEM_CREATE_VARIABLE(pipe_spawner);
YA_ECS_USER_SYSTEM_CREATE_VARIABLE(pipe_destroyer);
YA_ECS_USER_SYSTEM_CREATE_VARIABLE(pipe_mover);
YA_ECS_USER_SYSTEM_CREATE_VARIABLE(on_lose);

YA_ECS_USER_STATE_REGISTRATION_VARIABLE(score);
YA_ECS_USER_STATE_REGISTRATION_VARIABLE(lose);
YA_ECS_USER_STATE_REGISTRATION_VARIABLE(jumped);

struct player_data
{
    struct {
        float gravity;
        float jump_velocity;
        float max_velocity;
    } constants;

    struct {
        float y_velocity;
    } current_data;
};

struct pipe_data
{
    bool given_score;
    bool is_down_pipe;
};

ya_result_t
ya_ecs_user_system_update_player_function()
{
    static bool is_keydown = false;

    ya_result_t returns = YA_OK;

    YA_LOG(
        "MAIN",
        "%s entered.",
        __func__
    );

    struct ya_ll_entities_found_st *head = ya_ll_entities_found_spawn_node(
        (ya_ecs_entity_t){YA_ECS_ENTITY_UNSET_VALUE}
    );

    if(head == nullptr)
    {
        returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_ALLOCATION_FAILED);
        goto on_err;
    }

    struct ya_ll_keyboard_event_list_st *head_keyboard_event_list
        = nullptr;

    YA_RESULT_ON_ERR_EXT(
        ya_keyboard_event_get_list_head(&head_keyboard_event_list),
        result
    ) {
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    YA_RESULT_ON_ERR_EXT(
        YA_QUERY_ENTITY(
            entity,
            ya_query_component_in_entity_exists(
                entity,
                ya_ecs_engine_component_coord_registration
            ) &&
            ya_query_component_in_entity_exists(
                entity,
                ya_ecs_user_component_player_registration
            ),
            head
        ),
        result
    ) {
        if(
            YA_RESULT_HAS_CODE(result) &&
            YA_RESULT_IS_CODE_EQUAL(result, YA_QUERY_ERROR_CODE_QUERY_YIELDED_NO_MATCHES)
        ) {
            goto on_success;
        }
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    YA_LL_FOREACH(YA_LL_NEXT(head), entity_node)
    {
        ya_ecs_component_per_entity_index_t
            coord_component_per_entity_index  = 0,
            player_component_per_entity_index = 0;

        ya_ecs_entity_t current_entity_index = YA_LL_DATA(entity_node);

        YA_RESULT_ON_ERR_EXT(
            ya_query_component_in_entity(
                current_entity_index,
                ya_ecs_engine_component_coord_registration,
                &coord_component_per_entity_index
            ),
            result
        ) {
            returns = YA_RESULT_APPEND_TRACE(result);
            goto on_err;
        }


        YA_RESULT_ON_ERR_EXT(
            ya_query_component_in_entity(
                current_entity_index,
                ya_ecs_user_component_player_registration,
                &player_component_per_entity_index
            ),
            result
        ) {
            returns = YA_RESULT_APPEND_TRACE(result);
            goto on_err;
        }

        __auto_type coords = YA_ECS_COMPONENT_DATA_POINTER_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(
            current_entity_index, coord_component_per_entity_index, struct ya_type_coord_st);

        __auto_type player = YA_ECS_COMPONENT_DATA_POINTER_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(
            current_entity_index, player_component_per_entity_index, struct player_data);

        YA_LL_FOREACH(YA_LL_NEXT(head_keyboard_event_list), keypress)
        {
            switch(YA_LL_DATA(keypress).type)
            {
                case SDL_EVENT_KEY_DOWN:
                    switch(YA_LL_DATA(keypress).key.scancode)
                    {
                        case SDL_SCANCODE_SPACE:

                        if(!is_keydown) {
                            ya_ecs_state_value_i64_t i64 = 0;
                            YA_RESULT_ON_ERR_EXT(
                                ya_query_state_load_i64(
                                    ya_ecs_user_state_jumped_registration,
                                    &i64
                                ),
                                result
                            ) {
                                returns = YA_RESULT_APPEND_TRACE(result);
                                goto on_err;
                            }
                            i64++;
                            YA_RESULT_ON_ERR_EXT(
                                ya_query_state_save_i64(
                                    ya_ecs_user_state_jumped_registration,
                                    i64
                                ),
                                result
                            ) {
                                returns = YA_RESULT_APPEND_TRACE(result);
                                goto on_err;
                            }
                            player->current_data.y_velocity = player->constants.jump_velocity;
                            is_keydown = true;
                        }
                        break;

                        default:
                        break;
                    }
                break;

                case SDL_EVENT_KEY_UP:
                    switch(YA_LL_DATA(keypress).key.scancode)
                    {
                        case SDL_SCANCODE_SPACE:
                        is_keydown = false;
                        break;

                        default:
                        break;
                    }
                break;
            }
        }

        ya_ecs_state_value_f64_t dt;
        YA_RESULT_ON_ERR_EXT(
            ya_ecs_engine_state_deltatime_get(&dt),
            result
        ) {
            returns = YA_RESULT_APPEND_TRACE(result);
            goto on_err;
        }

        player->current_data.y_velocity -= (0.5 * player->constants.gravity * dt);
        coords->y += (player->current_data.y_velocity * dt);
        player->current_data.y_velocity -= (0.5 * player->constants.gravity * dt);
    }

on_success:

    if(head)
        ya_ll_entities_found_destroy_list(&head);

    return YA_OK;

on_err:

    if(head)
        ya_ll_entities_found_destroy_list(&head);

    return returns;
}


ya_result_t
user_system_pipe_spawner_function()
{
    constexpr double interval_step    = 2.0;
    static    double next_interval    = interval_step;
    static    double current_interval = 0.0;

    static bool first_call = true;

    const char
        *filename_pipe_down = "../../test/sprites/floppa/pipe_facing_down.png",
        *filename_pipe_up   = "../../test/sprites/floppa/pipe_facing_up.png";


    static SDL_FRect
        rect_pipe_down = {0},
        rect_pipe_up   = {0};

    if(first_call == true)
    {
        static SDL_Texture
            *texture_pipe_down = nullptr,
            *texture_pipe_up   = nullptr;

        texture_pipe_down = IMG_LoadTexture(
            ya_init_yabge_context()->sdl3.renderer,
            filename_pipe_down
        );

        if(texture_pipe_down == nullptr)
        {
            return YA_ERR_CODE_FORMAT(
                YA_COMMON_ERROR_CODE_SDL3_FAILURE,
                "IMG_LoadTexture failed:",
                "SDL_GetError: '%s'",
                SDL_GetError()
            );
        }

        texture_pipe_up = IMG_LoadTexture(
            ya_init_yabge_context()->sdl3.renderer,
            filename_pipe_up
        );

        if(texture_pipe_up == nullptr)
        {
            return YA_ERR_CODE_FORMAT(
                YA_COMMON_ERROR_CODE_SDL3_FAILURE,
                "IMG_LoadTexture failed:",
                "SDL_GetError: '%s'",
                SDL_GetError()
            );
        }

        if(
            SDL_GetTextureSize(
                texture_pipe_down, &rect_pipe_down.w, &rect_pipe_down.h
            ) == false
        ) {
            return YA_ERR_CODE_FORMAT(
                YA_COMMON_ERROR_CODE_SDL3_FAILURE,
                "SDL_GetTextureSize failed...", "SDL_GetError: '%s'",
                SDL_GetError()
            );
        }

        if(
            SDL_GetTextureSize(
                texture_pipe_up, &rect_pipe_up.w, &rect_pipe_up.h
            ) == false
        ) {
            return YA_ERR_CODE_FORMAT(
                YA_COMMON_ERROR_CODE_SDL3_FAILURE,
                "SDL_GetTextureSize failed...", "SDL_GetError: '%s'",
                SDL_GetError()
            );
        }

        SDL_DestroyTexture(texture_pipe_down);
        SDL_DestroyTexture(texture_pipe_up);

        first_call = false;
    }

    if(next_interval > current_interval)
    {
        ya_ecs_state_value_f64_t dt = 0.0;
        YA_RESULT_ON_ERR_EXT(
            ya_ecs_engine_state_deltatime_get(&dt),
            result
        ) {
            return YA_RESULT_APPEND_TRACE(result);
        }
        current_interval += dt;
        return YA_OK;
    }

    next_interval += interval_step;

    struct ya_type_coord_st
        coord_up_pipe_spawn = {
            .x = (float)WINDOW_WIDTH,
            .y = (float)(SDL_rand(WINDOW_HEIGHT/2 - WINDOW_HEIGHT/10) + (WINDOW_HEIGHT/2))
        },
        coord_down_pipe_spawn = {
            .x = (float)WINDOW_WIDTH,
            .y = (float)(coord_up_pipe_spawn.y - (rect_pipe_down.h*COMMON_SCALE) - (WINDOW_HEIGHT/3))
        };

    struct ya_ecs_component_registry_and_data_ast pipe_up_sprite_components[] = {
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_user_component_pipe_registration,
            .data = nullptr
        },
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_engine_component_collision_box_registration,
            .data = &(struct ya_ecs_engine_component_collision_box_data_st) {
                .collided_entites = ya_ll_collided_entities_spawn_node((ya_ecs_entity_t){YA_ECS_ENTITY_UNSET_VALUE}),
                .flags = {
                    .inherit_rect_from_component = true
                }
            }
        },
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_engine_component_sprite_registration,
            .data = &(struct ya_ecs_engine_component_sprite_data_st) {
                .filepath = strdup(filename_pipe_up),
                .texture  = nullptr,
                .flags.update_rect_component_with_texture_rect = true
            }
        },
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_engine_component_coord_registration,
            .data = &coord_up_pipe_spawn
        },
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_engine_component_scale_registration,
            .data = &(ya_type_scale_t){COMMON_SCALE}
        },
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_engine_component_rect_registration,
            .data = &(ya_type_rect_t){0}
        }
    };

    struct ya_ecs_component_registry_and_data_ast pipe_down_sprite_components[] = {
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_user_component_pipe_registration,
            .data = &(struct pipe_data) {
                .is_down_pipe = true,
                .given_score  = false
            }
        },
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_engine_component_collision_box_registration,
            .data = &(struct ya_ecs_engine_component_collision_box_data_st) {
                .collided_entites = ya_ll_collided_entities_spawn_node((ya_ecs_entity_t){YA_ECS_ENTITY_UNSET_VALUE}),
                .flags = {
                    .inherit_rect_from_component = true
                }
            }
        },
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_engine_component_sprite_registration,
            .data = &(struct ya_ecs_engine_component_sprite_data_st) {
                .filepath = strdup(filename_pipe_down),
                .texture  = nullptr,
                .flags.update_rect_component_with_texture_rect = true
            }
        },
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_engine_component_coord_registration,
            .data = &coord_down_pipe_spawn
        },
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_engine_component_scale_registration,
            .data = &(ya_type_scale_t){COMMON_SCALE}
        },
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_engine_component_rect_registration,
            .data = &(ya_type_rect_t){0}
        }
    };

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_entity_spawn(
            pipe_up_sprite_components,
            YA_ECS_COMPONENT_REGISTRY_AND_DATA_COUNT(pipe_up_sprite_components),
            nullptr
        ),
        result
    ) {
        return YA_RESULT_APPEND_TRACE(result);
    }

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_entity_spawn(
            pipe_down_sprite_components,
            YA_ECS_COMPONENT_REGISTRY_AND_DATA_COUNT(pipe_up_sprite_components),
            nullptr
        ),
        result
    ) {
        return YA_RESULT_APPEND_TRACE(result);
    }

    return YA_OK;

}

ya_result_t
user_system_pipe_mover_function()
{
    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    YA_LOG(
        "MAIN",
        "%s entered.",
        __func__
    );

    struct ya_ll_entities_found_st *head = ya_ll_entities_found_spawn_node(
        (ya_ecs_entity_t){YA_ECS_ENTITY_UNSET_VALUE}
    );

    if(head == nullptr)
    {
        returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_ALLOCATION_FAILED);
        goto on_err;
    }

    YA_RESULT_ON_ERR_EXT(
        YA_QUERY_ENTITY(
            entity,
            ya_query_component_in_entity_exists(
                entity,
                ya_ecs_user_component_pipe_registration
            ) &&
            ya_query_component_in_entity_exists(
                entity,
                ya_ecs_engine_component_coord_registration
            ),
            head
        ),
        result
    ) {
        if(
            YA_RESULT_HAS_CODE(result) &&
            YA_RESULT_IS_CODE_EQUAL(result, YA_QUERY_ERROR_CODE_QUERY_YIELDED_NO_MATCHES)
        ) {
            goto on_success;
        }
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    YA_LL_FOREACH(YA_LL_NEXT(head), entity_node)
    {
        ya_ecs_component_per_entity_index_t
            coord_component_per_entity_index  = 0;

        ya_ecs_entity_t current_entity_index = YA_LL_DATA(entity_node);

        YA_RESULT_ON_ERR_EXT(
            ya_query_component_in_entity(
                current_entity_index,
                ya_ecs_engine_component_coord_registration,
                &coord_component_per_entity_index
            ),
            result
        ) {
            returns = YA_RESULT_APPEND_TRACE(result);
            goto on_err;
        }

        __auto_type coords = YA_ECS_COMPONENT_DATA_POINTER_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(
            current_entity_index, coord_component_per_entity_index, struct ya_type_coord_st);

        ya_ecs_state_value_f64_t dt;
        YA_RESULT_ON_ERR_EXT(
            ya_ecs_engine_state_deltatime_get(&dt),
            result
        ) {
            returns = YA_RESULT_APPEND_TRACE(result);
            goto on_err;
        }

        coords->x += PIPE_VELOCITY * dt;
    }

on_success:
    if(head)
        ya_ll_entities_found_destroy_list(&head);
    return YA_OK;
on_err:
    if(head)
        ya_ll_entities_found_destroy_list(&head);
    return returns;
}


ya_result_t
user_system_pipe_destroyer_function()
{
    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    YA_LOG(
        "MAIN",
        "%s entered.",
        __func__
    );

    struct ya_ll_entities_found_st *head = ya_ll_entities_found_spawn_node(
        (ya_ecs_entity_t){YA_ECS_ENTITY_UNSET_VALUE}
    );

    if(head == nullptr)
    {
        returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_ALLOCATION_FAILED);
        goto on_err;
    }

    YA_RESULT_ON_ERR_EXT(
        YA_QUERY_ENTITY(
            entity,
            ya_query_component_in_entity_exists(
                entity,
                ya_ecs_user_component_pipe_registration
            ) &&
            ya_query_component_in_entity_exists(
                entity,
                ya_ecs_engine_component_coord_registration
            ),
            head
        ),
        result
    ) {
        if(
            YA_RESULT_HAS_CODE(result) &&
            YA_RESULT_IS_CODE_EQUAL(result, YA_QUERY_ERROR_CODE_QUERY_YIELDED_NO_MATCHES)
        ) {
            goto on_success;
        }
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    YA_LL_FOREACH(YA_LL_NEXT(head), entity_node)
    {
        ya_ecs_component_per_entity_index_t
            coord_component_per_entity_index = 0;

        ya_ecs_entity_t current_entity_index = YA_LL_DATA(entity_node);

        YA_RESULT_ON_ERR_EXT(
            ya_query_component_in_entity(
                current_entity_index,
                ya_ecs_engine_component_coord_registration,
                &coord_component_per_entity_index
            ),
            result
        ) {
            returns = YA_RESULT_APPEND_TRACE(result);
            goto on_err;
        }

        __auto_type coords = YA_ECS_COMPONENT_DATA_POINTER_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(
            current_entity_index, coord_component_per_entity_index, struct ya_type_coord_st);


        if(coords->x < 0.0) {
            YA_RESULT_ON_ERR_EXT(
                ya_ecs_entity_destroy(YA_LL_DATA(entity_node)),
                result
            ) {
                returns = YA_RESULT_APPEND_TRACE(result);
                goto on_err;
            }
        }
    }

    on_success:

        if(head)
            ya_ll_entities_found_destroy_list(&head);
        return YA_OK;
    on_err:
        if(head)
            ya_ll_entities_found_destroy_list(&head);
        return returns;
}

ya_result_t
ya_ecs_user_system_update_score_function()
{

    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    YA_LOG(
        "MAIN",
        "%s entered.",
        __func__
    );

    struct ya_ll_entities_found_st *head = ya_ll_entities_found_spawn_node(
        (ya_ecs_entity_t){YA_ECS_ENTITY_UNSET_VALUE}
    );

    if(head == nullptr)
    {
        returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_ALLOCATION_FAILED);
        goto on_err;
    }

    YA_RESULT_ON_ERR_EXT(
        YA_QUERY_ENTITY(
            entity,
            ya_query_component_in_entity_exists(
                entity,
                ya_ecs_user_component_pipe_registration
            ) &&
            ya_query_component_in_entity_exists(
                entity,
                ya_ecs_engine_component_coord_registration
            ) &&
            ya_query_component_in_entity_exists(
                entity,
                ya_ecs_engine_component_rect_registration
            ) &&
            ya_query_component_in_entity_exists(
                entity,
                ya_ecs_engine_component_sprite_registration
            ),
            head
        ),
        result
    ) {
        if(
            YA_RESULT_HAS_CODE(result) &&
            YA_RESULT_IS_CODE_EQUAL(result, YA_QUERY_ERROR_CODE_QUERY_YIELDED_NO_MATCHES)
        ) {
            goto on_success;
        }
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    YA_LL_FOREACH(YA_LL_NEXT(head), entity_node)
    {
        ya_ecs_component_per_entity_index_t
            coord_component_per_entity_index  = 0,
            rect_component_per_entity_index   = 0,
            pipe_component_per_entity_index   = 0,
            sprite_component_per_entity_index = 0;

        ya_ecs_entity_t
            current_entity_index = YA_LL_DATA(entity_node);

        YA_RESULT_ON_ERR_EXT(
            ya_query_component_in_entity(
                current_entity_index,
                ya_ecs_user_component_pipe_registration,
                &pipe_component_per_entity_index
            ),
            result
        ) {
            returns = YA_RESULT_APPEND_TRACE(result);
            goto on_err;
        }

        __auto_type pipe_data = YA_ECS_COMPONENT_DATA_POINTER_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(
            current_entity_index, pipe_component_per_entity_index, struct pipe_data);

        if(
            pipe_data->given_score  == true ||
            pipe_data->is_down_pipe == false
        ) continue;

        YA_RESULT_ON_ERR_EXT(
            ya_query_component_in_entity(
                current_entity_index,
                ya_ecs_engine_component_coord_registration,
                &coord_component_per_entity_index
            ),
            result
        ) {
            returns = YA_RESULT_APPEND_TRACE(result);
            goto on_err;
        }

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

        __auto_type coords = YA_ECS_COMPONENT_DATA_POINTER_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(
            current_entity_index, coord_component_per_entity_index, struct ya_type_coord_st);

        __auto_type rect = YA_ECS_COMPONENT_DATA_POINTER_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(
            current_entity_index, rect_component_per_entity_index, struct ya_type_rect_st);

        if((coords->x + (rect->width / 2)) < WINDOW_WIDTH/2) {
            pipe_data->given_score = true;
            ya_ecs_state_value_i64_t i64 = 0;
            YA_RESULT_ON_ERR_EXT(
                ya_query_state_load_i64(
                    ya_ecs_user_state_score_registration,
                    &i64
                ),
                result
            ) {
                returns = YA_RESULT_APPEND_TRACE(result);
                goto on_err;
            }
            i64++;
            YA_RESULT_ON_ERR_EXT(
                ya_query_state_save_i64(
                    ya_ecs_user_state_score_registration,
                    i64
                ),
                result
            ) {
                returns = YA_RESULT_APPEND_TRACE(result);
                goto on_err;
            }
        }
    }

on_success:

    if(head)
        ya_ll_entities_found_destroy_list(&head);
    return YA_OK;

on_err:

    if(head)
        ya_ll_entities_found_destroy_list(&head);
    return returns;
}

ya_result_t
game_restart()
{
    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    YA_LOG(
        "MAIN",
        "%s entered.",
        __func__
    );

    struct ya_ll_entities_found_st *head = ya_ll_entities_found_spawn_node(
        (ya_ecs_entity_t){YA_ECS_ENTITY_UNSET_VALUE}
    );

    if(head == nullptr)
    {
        returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_ALLOCATION_FAILED);
        goto on_err;
    }

    YA_RESULT_ON_ERR_EXT(
        YA_QUERY_ENTITY(
            entity,
            ya_query_component_in_entity_exists(
                entity,
                ya_ecs_user_component_pipe_registration
            ),
            head
        ),
        result
    ) {
        if(
            YA_RESULT_HAS_CODE(result) &&
            YA_RESULT_IS_CODE_EQUAL(result, YA_QUERY_ERROR_CODE_QUERY_YIELDED_NO_MATCHES)
        ) {
            goto after_destroying_pipes;
        }
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    YA_LL_FOREACH(YA_LL_NEXT(head), entity_node)
    {
        YA_RESULT_ON_ERR_EXT(
            ya_ecs_entity_destroy(YA_LL_DATA(entity_node)),
            result
        ) {
            return YA_RESULT_APPEND_TRACE(result);
            goto on_err;
        }
    }

after_destroying_pipes:

    ya_ll_entities_found_destroy_list(&head);

    head = ya_ll_entities_found_spawn_node(
        (ya_ecs_entity_t){YA_ECS_ENTITY_UNSET_VALUE}
    );
    // YA_RESULT_ON_ERR_EXT(
    //     YA_QUERY_ENTITY(
    //         entity,
    //         ya_query_component_in_entity_exists(
    //             entity,
    //             ya_ecs_user_component_player_registration
    //         ) &&
    //         ya_query_component_in_entity_exists(
    //             entity,
    //             ya_ecs_engine_component_coord_registration
    //         ),
    //         head
    //     ),
    //     result
    // ) {
    //     returns = YA_RESULT_APPEND_TRACE(result);
    //     goto on_err;
    // }

    YA_LL_FOREACH(YA_LL_NEXT(head), entity_node)
    {
        YA_RESULT_ON_ERR_EXT(
            ya_ecs_entity_destroy(YA_LL_DATA(entity_node)),
            result
        ) {
            return YA_RESULT_APPEND_TRACE(result);
            goto on_err;
        }
    }

after_moving_player:

    if(head)
        ya_ll_entities_found_destroy_list(&head);

on_success:
    if(head)
        ya_ll_entities_found_destroy_list(&head);
    return YA_OK;

on_err:
    if(head)
        ya_ll_entities_found_destroy_list(&head);
    return returns;
}

ya_result_t
ya_ecs_user_system_on_lose_function()
{

    ya_result_t returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_UNKNOWN);

    YA_LOG(
        "MAIN",
        "%s entered.",
        __func__
    );

    struct ya_ll_entities_found_st *head = ya_ll_entities_found_spawn_node(
        (ya_ecs_entity_t){YA_ECS_ENTITY_UNSET_VALUE}
    );

    if(head == nullptr)
    {
        returns = YA_ERR_CODE_ONLY(YA_COMMON_ERROR_CODE_ALLOCATION_FAILED);
        goto on_err;
    }

    YA_RESULT_ON_ERR_EXT(
        YA_QUERY_ENTITY(
            entity,
            ya_query_component_in_entity_exists(
                entity,
                ya_ecs_user_component_player_registration
            ) &&
            ya_query_component_in_entity_exists(
                entity,
                ya_ecs_engine_component_collision_box_registration
            ) &&
            ya_query_component_in_entity_exists(
                entity,
                ya_ecs_engine_component_coord_registration
            ) &&
            ya_query_component_in_entity_exists(
                entity,
                ya_ecs_engine_component_rect_registration
            ),
            head
        ),
        result
    ) {
        if(
            YA_RESULT_HAS_CODE(result) &&
            YA_RESULT_IS_CODE_EQUAL(result, YA_QUERY_ERROR_CODE_QUERY_YIELDED_NO_MATCHES)
        ) {
            goto on_success;
        }
        returns = YA_RESULT_APPEND_TRACE(result);
        goto on_err;
    }

    YA_LL_FOREACH(YA_LL_NEXT(head), entity_node)
    {
        ya_ecs_component_per_entity_index_t
            collision_component_per_entity_index = 0,
            coord_component_per_entity_index     = 0,
            rect_component_per_entity_index      = 0;

        ya_ecs_entity_t
            current_entity_index = YA_LL_DATA(entity_node);

        YA_RESULT_ON_ERR_EXT(
            ya_query_component_in_entity(
                current_entity_index,
                ya_ecs_engine_component_collision_box_registration,
                &collision_component_per_entity_index
            ),
            result
        ) {
            returns = YA_RESULT_APPEND_TRACE(result);
            goto on_err;
        }


        YA_RESULT_ON_ERR_EXT(
            ya_query_component_in_entity(
                current_entity_index,
                ya_ecs_engine_component_coord_registration,
                &coord_component_per_entity_index
            ),
            result
        ) {
            returns = YA_RESULT_APPEND_TRACE(result);
            goto on_err;
        }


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


        __auto_type collision = YA_ECS_COMPONENT_DATA_POINTER_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(
            current_entity_index, collision_component_per_entity_index, struct ya_ecs_engine_component_collision_box_data_st);

        __auto_type coord = YA_ECS_COMPONENT_DATA_POINTER_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(
            current_entity_index, coord_component_per_entity_index, struct ya_type_coord_st);

        __auto_type rect = YA_ECS_COMPONENT_DATA_POINTER_FROM_ENTITY_AND_COMPONENT_PER_ENTITY_INDEX(
            current_entity_index, rect_component_per_entity_index, struct ya_type_rect_st);

        if(
            YA_LL_NEXT(collision->collided_entites) != nullptr ||
            coord->y <= 0 ||
            coord->y + ((13*COMMON_SCALE)/2) >= WINDOW_HEIGHT
        ) {




            // break;
            YA_RESULT_ON_ERR_EXT(
                ya_query_state_save_i64(
                    ya_ecs_engine_state_quit_registration,
                    YA_ECS_ENGINE_STATE_QUIT_VALUE_QUIT
                ),
                result
            ) {
                returns = YA_RESULT_APPEND_TRACE(result);
                goto on_err;
            }
        }
    }

on_success:

    if(head)
        ya_ll_entities_found_destroy_list(&head);
    return YA_OK;

on_err:

    if(head)
        ya_ll_entities_found_destroy_list(&head);
    return returns;
}

YA_MAIN_ENTRY {

    if(YA_MAIN_ENTRY_ARGC_NAME < 1)
        return 1;

/*** COMPONENTS */

    YA_ECS_USER_COMPONENT_REGISTRATION_FINALIZE(
        player,
        struct player_data,
        nullptr
    );

    YA_ECS_USER_COMPONENT_REGISTRATION_FINALIZE(
        pipe,
        struct pipe_data,
        nullptr
    );

    YA_RESULT_ON_ERR_EXT(
        ya_init(
            YA_MAIN_ENTRY_ARGV_VALUE_SAFE,
            YA_MAIN_ENTRY_ARGC_VALUE_SAFE,
            (struct ya_window_data_ast) {
                .flags = 0,
                .size = {
                    .height = WINDOW_HEIGHT,
                    .width  = WINDOW_WIDTH
                },
                .title = __FILE__
            }
        ),
        result
    ) {
        YA_RESULT_PRINTER(result);
        return 1;
    }

/*** SYSTEMS */

    YA_RESULT_ON_ERR_EXT(
        YA_ECS_USER_SYSTEM_FINALIZE_AND_ADD(
            on_lose,
            ya_ecs_user_system_on_lose_function,
            1
        ),
        result
    ) {
        YA_RESULT_PRINTER(result);
        return 1;
    }

    YA_RESULT_ON_ERR_EXT(
        YA_ECS_USER_SYSTEM_FINALIZE_AND_ADD(
            update_player,
            ya_ecs_user_system_update_player_function,
            1
        ),
        result
    ) {
        YA_RESULT_PRINTER(result);
        return 1;
    }

    YA_RESULT_ON_ERR_EXT(
        YA_ECS_USER_SYSTEM_FINALIZE_AND_ADD(
            update_score,
            ya_ecs_user_system_update_score_function,
            1
        ),
        result
    ) {
        YA_RESULT_PRINTER(result);
        return 1;
    }


    YA_RESULT_ON_ERR_EXT(
        YA_ECS_USER_SYSTEM_FINALIZE_AND_ADD(
            pipe_spawner,
            user_system_pipe_spawner_function,
            1
        ),
        result
    ) {
        YA_RESULT_PRINTER(result);
        return 1;
    }


    YA_RESULT_ON_ERR_EXT(
        YA_ECS_USER_SYSTEM_FINALIZE_AND_ADD(
            pipe_mover,
            user_system_pipe_mover_function,
            2
        ),
        result
    ) {
        YA_RESULT_PRINTER(result);
        return 1;
    }


    YA_RESULT_ON_ERR_EXT(
        YA_ECS_USER_SYSTEM_FINALIZE_AND_ADD(
            pipe_destroyer,
            user_system_pipe_destroyer_function,
            3
        ),
        result
    ) {
        YA_RESULT_PRINTER(result);
        return 1;
    }

/*** STATES */

    YA_RESULT_ON_ERR_EXT(
        YA_ECS_USER_STATE_REGISTRATION_FINALIZE_AND_ADD(
            jumped,
            YA_ECS_STATE_TYPE_I64,
            (union ya_ecs_state_value_un){.i64 = 0}
        ),
        result
    ) {
        YA_RESULT_PRINTER(result);
        return 1;
    }

    YA_RESULT_ON_ERR_EXT(
        YA_ECS_USER_STATE_REGISTRATION_FINALIZE_AND_ADD(
            score,
            YA_ECS_STATE_TYPE_I64,
            (union ya_ecs_state_value_un){.i64 = 0}
        ),
        result
    ) {
        YA_RESULT_PRINTER(result);
        return 1;
    }

    struct ya_ecs_component_registry_and_data_ast player_sprite_components[] = {
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_user_component_player_registration,
            .data = &(struct player_data)
            {
                .constants = {
                    .gravity       = GRAVITY_CONSTANT,
                    .jump_velocity = JUMP_VELOCITY,
                    .max_velocity  = MAX_VELOCITY
                },
                .current_data = {
                    .y_velocity    = 0.0
                }
            }
        },
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_engine_component_collision_box_registration,
            .data = &(struct ya_ecs_engine_component_collision_box_data_st) {
                .collided_entites = ya_ll_collided_entities_spawn_node((ya_ecs_entity_t){YA_ECS_ENTITY_UNSET_VALUE}),
                .flags = {
                    .inherit_rect_from_component = true
                }
            }
        },
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_engine_component_sprite_registration,
            .data = &(struct ya_ecs_engine_component_sprite_data_st) {
                .filepath = strdup("../../test/sprites/floppa/floppa_flopper.png"),
                .texture  = nullptr,
                .flags.update_rect_component_with_texture_rect = true
            }
        },
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_engine_component_coord_registration,
            .data = &(ya_type_coord_t){
                .x = (float){WINDOW_WIDTH/2  - ((17*COMMON_SCALE)/2)}, //shhhh
                .y = (float){WINDOW_HEIGHT/2 - ((13*COMMON_SCALE)/2)}
            }
        },
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_engine_component_scale_registration,
            .data = &(ya_type_scale_t){COMMON_SCALE}
        },
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_engine_component_rect_registration,
            .data = &(ya_type_rect_t){0}
        }
    };

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_entity_spawn(
            player_sprite_components,
            YA_ECS_COMPONENT_REGISTRY_AND_DATA_COUNT(player_sprite_components),
            nullptr
        ),
        result
    ) {
        YA_RESULT_PRINTER(result);
        return 1;
    }

    struct ya_ecs_component_registry_and_data_ast text_components[] = {
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_engine_component_text_registration,
            .data = &(struct ya_ecs_engine_component_text_data_st) {
                .format = strdup("Framerate: %S\nEntities: %S\nComponents: %S\nJumped: %S\nScore: %S"),
                .args = {
                    ya_ecs_engine_state_framerate_registration,
                    ya_ecs_engine_state_entities_registration,
                    ya_ecs_engine_state_components_registration,
                    ya_ecs_user_state_jumped_registration,
                    ya_ecs_user_state_score_registration
                },
                .font = {
                    .file = strdup("../../test/fonts/Inconsolata-Regular.ttf"),
                    .foreground = (SDL_Color) {
                        .a = 0, .r = 0, .g = 0, .b = 0
                    },
                    .pt = 22,
                    .outline = 0
                }
            }
        },
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_engine_component_coord_registration,
            .data = &(ya_type_coord_t){
                .x = (float){0}, //shhhh
                .y = (float){0}
            }
        }
    };


    YA_RESULT_ON_ERR_EXT(
        ya_ecs_entity_spawn(
            text_components,
            YA_ECS_COMPONENT_REGISTRY_AND_DATA_COUNT(text_components),
            nullptr
        ),
        result
    ) {
        YA_RESULT_PRINTER(result);
        return 1;
    }

    struct ya_ecs_component_registry_and_data_ast whoosh_components[] = {
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_engine_component_sound_registration,
            .data = &(struct ya_ecs_engine_component_sound_data_st) {
                .audio_file = strdup("../../test/sounds/flappy_whoosh_short.wav"),
                .trigger = ya_ecs_user_state_jumped_registration
            }
        },
    };

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_entity_spawn(
            whoosh_components,
            YA_ECS_COMPONENT_REGISTRY_AND_DATA_COUNT(whoosh_components),
            nullptr
        ),
        result
    ) {
        YA_RESULT_PRINTER(result);
        return 1;
    }

    struct ya_ecs_component_registry_and_data_ast score_up_components[] = {
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_engine_component_sound_registration,
            .data = &(struct ya_ecs_engine_component_sound_data_st) {
                .audio_file = strdup("../../test/sounds/score_up_low_vol.wav"),
                .trigger = ya_ecs_user_state_score_registration
            }
        },
    };

    YA_RESULT_ON_ERR_EXT(
        ya_ecs_entity_spawn(
            score_up_components,
            YA_ECS_COMPONENT_REGISTRY_AND_DATA_COUNT(score_up_components),
            nullptr
        ),
        result
    ) {
        YA_RESULT_PRINTER(result);
        return 1;
    }


    ya_dt_set_framerate(240);

    YA_MAIN_LOOP {
        bool quit;
        YA_RESULT_ON_ERR_EXT(
            ya_ecs_engine_state_quit_should_quit(&quit),
            result
        ) {
            YA_RESULT_PRINTER(result);
            return 1;
        }
        if(quit) {
            break;
        }
    }

    ya_uninit();
    return 0;
}
