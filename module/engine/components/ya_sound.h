#pragma once
#include "../ecs/ya_ecs.h"
#include <SDL3/SDL_surface.h>
#include <SDL3/SDL_render.h>
#include "../../../lib/sds/sds.h"

#define YA_SOUND_MAX_STREAMS 8

struct ya_ecs_engine_component_sound_data_st
{
    char *audio_file;
    struct ya_ecs_state_st trigger;

    Uint8*                      __wav_data;
    Uint32                      __wav_data_len;
    SDL_AudioStream*            __stream;
    union ya_ecs_state_value_un __prev_trigger_value;
    bool                        __playing;
};

YA_ECS_ENGINE_COMPONENT_REGISTRATION_CREATE_VARIABLE_HEADER(sound);

[[nodiscard]]
ya_result_t
ya_ecs_engine_component_sound_sweeper(
    YA_IN ya_ecs_component_data_t *i_component_data
);

void
ya_ecs_engine_component_sound_finalize();
