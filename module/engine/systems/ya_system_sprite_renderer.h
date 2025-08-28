#pragma once
#include "../ecs/ya_ecs.h"

/*** SYSTEMS */
YA_ECS_ENGINE_SYSTEM_CREATE_VARIABLE_HEADER(sprite_renderer);

[[nodiscard]]
ya_result_t
ya_ecs_engine_system_sprite_renderer_function();

[[nodiscard]]
ya_result_t
ya_ecs_engine_system_sprite_renderer_finalize_and_add();
