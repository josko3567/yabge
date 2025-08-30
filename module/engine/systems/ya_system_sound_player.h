#pragma once
#include "../ecs/ya_ecs.h"
#include <SDL3/SDL.h>

#define YA_ECS_ENGINE_SYSTEM_SOUND_PLAYER_LOG_NAMESPACE_INFO \
    "YA_ECS_ENGINE_SYSTEM_SOUND_PLAYER_INFO"
#define YA_ECS_ENGINE_SYSTEM_SOUND_PLAYER_LOG_NAMESPACE_TRACE \
    "YA_ECS_ENGINE_SYSTEM_SOUND_PLAYER_TRACE"
#define YA_ECS_ENGINE_SYSTEM_SOUND_PLAYER_LOG_NAMESPACE_WARNING \
    "YA_ECS_ENGINE_SYSTEM_SOUND_PLAYER_WARNING"
#define YA_ECS_ENGINE_SYSTEM_SOUND_PLAYER_LOG_NAMESPACE_ERROR \
    "YA_ECS_ENGINE_SYSTEM_SOUND_PLAYER_ERROR"

/*** SYSTEMS */
YA_ECS_ENGINE_SYSTEM_CREATE_VARIABLE_HEADER(sound_player);

[[nodiscard]]
ya_result_t
ya_ecs_engine_system_sound_player_function();

[[nodiscard]]
ya_result_t
ya_ecs_engine_system_sound_player_finalize_and_add();
