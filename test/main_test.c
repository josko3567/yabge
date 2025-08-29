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

#include "../module/engine/states/ya_state_quit.h"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_stdinc.h>

#define WINDOW_WIDTH 1280
#define WINDOW_HEIGHT 720
#define COMMON_SCALE  5.0

#define GRAVITY_CONSTANT  (-5.0)
#define JUMP_VELOCITY    (-50.0)
#define MAX_VELOCITY       50.0

YA_ECS_USER_COMPONENT_REGISTRATION_CREATE_VARIABLE(player);
YA_ECS_USER_SYSTEM_CREATE_VARIABLE(update_player);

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

        coords->y += player->current_data.y_velocity;
        player->current_data.y_velocity -= player->constants.gravity;

        // player->current_data.y_velocity =
        //     player->current_data.y_velocity > player->constants.max_velocity
        //         ? player->constants.max_velocity
        //         : player->current_data.y_velocity < -player->constants.max_velocity
        //             ? -player->constants.max_velocity
        //             : player->current_data.y_velocity;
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

    YA_ECS_USER_COMPONENT_REGISTRATION_FINALIZE(
        player,
        void*,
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


    struct ya_ecs_component_registry_and_data_ast player_sprite_components[] = {
        (struct ya_ecs_component_registry_and_data_ast) {
            .registration = ya_ecs_user_component_player_registration,
            .data = &(struct player_data)
            {
                .constants = {
                    .gravity       = GRAVITY_CONSTANT,
                    .jump_velocity = JUMP_VELOCITY, // love sdl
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
                .filepath = strdup("./test/sprites/floppa/floppa_flopper.png"),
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

    // for(int i = 0; i < 40; i++)
    // {
    //     struct ya_ecs_component_registry_and_data_ast player_sprite_components[] = {
    //         (struct ya_ecs_component_registry_and_data_ast) {
    //             .registration = ya_ecs_engine_component_collision_box_registration,
    //             .data = &(struct ya_ecs_engine_component_collision_box_data_st) {
    //                 .collided_entites = ya_ll_collided_entities_spawn_node((ya_ecs_entity_t){YA_ECS_ENTITY_UNSET_VALUE}),
    //                 .flags = {
    //                     .inherit_rect_from_component = true
    //                 }
    //             }
    //         },
    //         (struct ya_ecs_component_registry_and_data_ast) {
    //             .registration = ya_ecs_engine_component_sprite_registration,
    //             .data = &(struct ya_ecs_engine_component_sprite_data_st) {
    //                 .filepath = strdup("./test/sprites/floppa/floppa_flopper.png"),
    //                 .texture  = nullptr,
    //                 .flags.use_rect_component_for_texture_rect = true
    //             }
    //         },
    //         (struct ya_ecs_component_registry_and_data_ast) {
    //             .registration = ya_ecs_engine_component_coord_registration,
    //             .data = &(ya_type_coord_t){
    //                 .x = (float)(SDL_rand(800) + 200),
    //                 .y = (float)(SDL_rand(500) + 100)
    //             }
    //         },
    //         (struct ya_ecs_component_registry_and_data_ast) {
    //             .registration = ya_ecs_engine_component_scale_registration,
    //             .data = &(ya_type_scale_t){(float)(SDL_randf() + 1.0)}
    //         },
    //         (struct ya_ecs_component_registry_and_data_ast) {
    //             .registration = ya_ecs_engine_component_rect_registration,
    //             .data = &(ya_type_rect_t){
    //                 .height = (float)(SDL_rand(50) + 1),
    //                 .width  = (float)(SDL_rand(50) + 1)
    //             }
    //         }
    //     };

    //     YA_RESULT_ON_ERR_EXT(
    //         ya_ecs_entity_spawn(
    //             player_sprite_components,
    //             YA_ECS_COMPONENT_REGISTRY_AND_DATA_COUNT(player_sprite_components),
    //             nullptr
    //         ),
    //         result
    //     ) {
    //         YA_RESULT_PRINTER(result);
    //         return 1;
    //     }
    // }

    ya_dt_set_framerate(60);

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
            printf("we quit!\n");
            break;
        }
    }

    ya_uninit();
    return 0;
}
