#pragma once
#include "../ecs/ya_ecs.h"
#include <SDL3/SDL_render.h>

/*** COMPONENTS */
YA_ECS_ENGINE_COMPONENT_REGISTRATION_CREATE_VARIABLE_HEADER(sprite);

struct ya_ecs_engine_component_sprite_data_st
{
    char *filepath;
    SDL_Texture *texture;
    struct {
        bool use_rect_component_for_texture_rect;
        bool update_rect_component_with_texture_rect;
    } flags;
};

[[nodiscard]]
ya_result_t
ya_ecs_engine_component_sprite_sweeper(
    YA_IN ya_ecs_component_data_t *i_component_data
);

void
ya_ecs_engine_component_sprite_finalize();
