#pragma once
#include "../ecs/ya_ecs.h"

YA_ECS_ENGINE_SYSTEM_CREATE_VARIABLE_HEADER(delayed_entity_destroyer);
YA_ECS_ENGINE_SYSTEM_CREATE_VARIABLE_HEADER(delayed_component_destroyer);


ya_result_t ya_ecs_system_delayed_entity_destroyer_add();
ya_result_t ya_ecs_system_delayed_component_destroyer_add();
