#pragma once
#include "../ecs/ya_ecs.h"
#include <limits.h>

#define YA_ECS_ENGINE_STATE_DELTATIME_DEFAULT_VALUE (union ya_ecs_state_value_un){.f64 = 0.0}
#define YA_ECS_ENGINE_STATE_FRAMERATE_DEFAULT_VALUE (union ya_ecs_state_value_un){.f64 = 0.0}

YA_ECS_ENGINE_STATE_REGISTRATION_VARIABLE_HEADER(deltatime);
YA_ECS_ENGINE_STATE_REGISTRATION_VARIABLE_HEADER(framerate);

[[nodiscard]]
ya_result_t
ya_ecs_engine_state_quit_registration_finalize_and_add();

[[nodiscard]]
ya_result_t
ya_ecs_engine_state_quit_should_quit(
    YA_OUT bool *o_result
);
