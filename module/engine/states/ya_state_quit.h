#pragma once
#include "../ecs/ya_ecs.h"
#include <limits.h>

enum ya_ecs_engine_state_quit_value_en : ya_ecs_state_value_i64_t {
    YA_ECS_ENGINE_STATE_QUIT_VALUE_CONTINUE,
    YA_ECS_ENGINE_STATE_QUIT_VALUE_QUIT
};

#define YA_ECS_ENGINE_STATE_QUIT_DEFAULT_VALUE (union ya_ecs_state_value_un){.i64 = YA_ECS_ENGINE_STATE_QUIT_VALUE_CONTINUE}

YA_ECS_ENGINE_STATE_REGISTRATION_VARIABLE_HEADER(quit);

[[nodiscard]]
ya_result_t
ya_ecs_engine_state_quit_registration_finalize_and_add();

[[nodiscard]]
ya_result_t
ya_ecs_engine_state_quit_should_quit(
    YA_OUT bool *o_result
);
