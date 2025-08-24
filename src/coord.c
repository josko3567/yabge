#include "../module/engine/ecs/ya_ecs.h"
#include "../module/engine/components/ya_coord.h"
#include "../module/engine/ya_types.h"

YA_ECS_ENGINE_COMPONENT_REGISTRATION_CREATE_VARIABLE(coord);

void
ya_ecs_engine_component_coord_finalize()
{
    YA_ECS_ENGINE_COMPONENT_REGISTRATION_FINALIZE(
        coord,
        ya_type_coord_t
    );
}
