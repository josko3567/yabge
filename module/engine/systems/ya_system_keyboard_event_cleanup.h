#pragma once
#include "../ecs/ya_ecs.h"

/*** SYSTEMS */
YA_ECS_ENGINE_SYSTEM_CREATE_VARIABLE_HEADER(keyboard_event_cleanup);

[[nodiscard]]
ya_result_t
ya_ecs_engine_system_keyboard_event_cleanup_function();

[[nodiscard]]
ya_result_t
ya_ecs_engine_system_keyboard_event_cleanup_finalize_and_add();
