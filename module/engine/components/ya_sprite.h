#pragma once
#include "../ecs/ya_ecs.h"
#include <SDL3/SDL_render.h>

#define YA_ECS_ENGINE_SYSTEM_SPRITE_RENDERER_LOG_NAMESPACE_INFO \
    "YA_ECS_ENGINE_SYSTEM_SPRITE_RENDERER_INFO"
#define YA_ECS_ENGINE_SYSTEM_SPRITE_RENDERER_LOG_NAMESPACE_TRACE \
    "YA_ECS_ENGINE_SYSTEM_SPRITE_RENDERER_TRACE"
#define YA_ECS_ENGINE_SYSTEM_SPRITE_RENDERER_LOG_NAMESPACE_WARNING \
    "YA_ECS_ENGINE_SYSTEM_SPRITE_RENDERER_WARNING"
#define YA_ECS_ENGINE_SYSTEM_SPRITE_RENDERER_LOG_NAMESPACE_ERROR \
    "YA_ECS_ENGINE_SYSTEM_SPRITE_RENDERER_ERROR"

/*** COMPONENTS */
YA_ECS_ENGINE_COMPONENT_REGISTRATION_CREATE_VARIABLE_HEADER(sprite);

struct ya_ecs_engine_component_sprite_data_st
{
    char *filepath;
    SDL_Texture *texture;
    struct {
        bool use_image_rect;
    } flags;
};

/*** SYSTEMS */
YA_ECS_ENGINE_SYSTEM_CREATE_VARIABLE_HEADER(sprite_renderer);

[[nodiscard]]
ya_result_t
ya_ecs_engine_system_sprite_renderer_sweeper(
    YA_IN ya_ecs_component_data_t *i_component_data
);

[[nodiscard]]
ya_result_t
ya_ecs_engine_system_sprite_renderer_function();

void
ya_ecs_engine_component_sprite_finalize();

[[nodiscard]]
ya_result_t
ya_ecs_engine_system_sprite_renderer_add();
