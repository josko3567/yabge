#pragma once
#include "../ecs/ya_ecs.h"
#define YA_ECS_ENGINE_STATE_DELTATIME_DEFAULT_VALUE (union ya_ecs_state_value_un){.f64 = 0.0}
#define YA_ECS_ENGINE_STATE_FRAMERATE_DEFAULT_VALUE (union ya_ecs_state_value_un){.f64 = 0.0}

YA_ECS_ENGINE_STATE_REGISTRATION_VARIABLE_HEADER(entities);
YA_ECS_ENGINE_STATE_REGISTRATION_VARIABLE_HEADER(components);

[[nodiscard]]
ya_result_t
ya_ecs_engine_state_entities_registration_finalize_and_add();

[[nodiscard]]
ya_result_t
ya_ecs_engine_state_components_registration_finalize_and_add();

[[nodiscard]]
ya_result_t
ya_ecs_engine_state_entities_update_value_from_global();

[[nodiscard]]
ya_result_t
ya_ecs_engine_state_components_update_value_from_global();
