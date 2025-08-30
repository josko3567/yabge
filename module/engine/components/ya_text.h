#pragma once
#include "../ecs/ya_ecs.h"
#include <SDL3/SDL_surface.h>
#include <SDL3/SDL_render.h>
#include "../../../lib/sds/sds.h"

#define YA_ECS_ENGINE_COMPONENT_TEXT_DATA_MAX_ARGS 7

struct ya_ecs_engine_component_text_data_st
{
    char *format;
    struct ya_ecs_state_st args[YA_ECS_ENGINE_COMPONENT_TEXT_DATA_MAX_ARGS];

    struct {
        char *file;
        float pt;
        SDL_Color foreground;
        int outline;
    } font;

    SDL_Surface *__text_surface;
    SDL_Texture *__text_texture;
};

YA_ECS_ENGINE_COMPONENT_REGISTRATION_CREATE_VARIABLE_HEADER(text);

[[nodiscard]]
ya_result_t
ya_ecs_engine_component_text_sweeper(
    YA_IN ya_ecs_component_data_t *i_component_data
);

void
ya_ecs_engine_component_text_finalize();
