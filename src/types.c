#include "../module/engine/ecs/ya_ecs.h"
#include "../module/engine/components/ya_coord.h"
#include "../module/engine/ya_types.h"

YA_ECS_ENGINE_COMPONENT_REGISTRATION_CREATE_VARIABLE(coord);
YA_ECS_ENGINE_COMPONENT_REGISTRATION_CREATE_VARIABLE(scale);
YA_ECS_ENGINE_COMPONENT_REGISTRATION_CREATE_VARIABLE(rect);

void
ya_ecs_engine_component_coord_finalize()
{
    YA_ECS_ENGINE_COMPONENT_REGISTRATION_FINALIZE(
        coord,
        ya_type_coord_t,
        nullptr
    );
}

void
ya_ecs_engine_component_scale_finalize()
{
    YA_ECS_ENGINE_COMPONENT_REGISTRATION_FINALIZE(
        scale,
        ya_type_scale_t,
        nullptr
    );
}

void
ya_ecs_engine_component_rect_finalize()
{
    YA_ECS_ENGINE_COMPONENT_REGISTRATION_FINALIZE(
        rect,
        ya_type_rect_t,
        nullptr
    );
}
