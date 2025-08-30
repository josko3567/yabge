#pragma once
#include "../ecs/ya_ecs.h"
#include <limits.h>

#define YA_ECS_ENGINE_STATE_DELTATIME_DEFAULT_VALUE (union ya_ecs_state_value_un){.f64 = 0.0}
#define YA_ECS_ENGINE_STATE_FRAMERATE_DEFAULT_VALUE (union ya_ecs_state_value_un){.f64 = 0.0}

YA_ECS_ENGINE_STATE_REGISTRATION_VARIABLE_HEADER(deltatime);
YA_ECS_ENGINE_STATE_REGISTRATION_VARIABLE_HEADER(framerate);

[[nodiscard]]
ya_result_t
ya_ecs_engine_state_deltatime_registration_finalize_and_add();

[[nodiscard]]
ya_result_t
ya_ecs_engine_state_framerate_registration_finalize_and_add();

[[nodiscard]]
ya_result_t
ya_ecs_engine_state_deltatime_get(
    YA_OUT ya_ecs_state_value_f64_t *o_dt
);

[[nodiscard]]
ya_result_t
ya_ecs_engine_state_framerate_get(
    YA_OUT ya_ecs_state_value_f64_t *o_dt
);
