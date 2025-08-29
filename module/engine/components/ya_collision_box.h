#pragma once
#include "../ecs/ya_ecs.h"
#include "../ya_types.h"
#include "../../common/ya_ll.h"

YA_LL_DEFINE_TEMPLATE(collided_entities, ya_ecs_entity_t);

struct ya_ecs_engine_component_collision_box_data_st
{
    ya_type_rect_t rect;
    struct ya_ll_collided_entities_st *collided_entites;

    struct {
        bool inherit_rect_from_component;
    } flags;
};

YA_ECS_ENGINE_COMPONENT_REGISTRATION_CREATE_VARIABLE_HEADER(collision_box);

void ya_ecs_engine_component_collision_box_finalize();
